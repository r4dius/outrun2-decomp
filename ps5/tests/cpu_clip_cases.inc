// Compare every clipped attribute with the previous vector implementation.
// The small CPU benchmark excludes shader interpretation and GPU submission.
class ClipParity final:public PcSoftD3D9Device {
public:
    ClipParity():PcSoftD3D9Device(1,1){}
    void run(bool benchmark){
        std::array<Vertex,3> inputs{};std::uint32_t random=0x5c19a27u;
        auto value=[&]{random=random*1664525u+1013904223u;return (float(random>>8)/16777216.f-.5f)*4.f;};
        for(unsigned trial=0;trial<4096;++trial){
            for(auto& v:inputs){
                for(auto& p:v.pos)p=value();
                for(auto& d:v.d)for(unsigned k=0;k<4;++k)d[k]=value();
                for(auto& t:v.t)for(unsigned k=0;k<4;++k)t[k]=value();v.fog=value();}
            if(trial<64){const float z[]{-.5f,0.f,.5f,1.f};
                for(unsigned k=0;k<3;++k){inputs[k].pos[2]=z[(trial>>(k*2))&3];inputs[k].pos[3]=.5f;}}
            captured_count=0;legacy(inputs);const auto expected=captured;const auto count=captured_count;
            captured_count=0;triangle(inputs[0],inputs[1],inputs[2]);
            check(captured_count==count,"Bounded CPU clipping preserves polygon size");
            check(std::memcmp(captured.data(),expected.data(),count*sizeof(Vertex))==0,"Bounded CPU clipping preserves all interpolated attributes");
        }
        if(!benchmark)return;
        for(unsigned crossing=0;crossing<2;++crossing){
            for(unsigned k=0;k<3;++k){inputs[k]=Vertex{};inputs[k].pos[0]=float(k)-1;inputs[k].pos[2]=crossing&&k==0?-.5f:.5f;inputs[k].pos[3]=1;}
            constexpr unsigned iterations=100000;
            const auto start=std::chrono::steady_clock::now();
            for(unsigned i=0;i<iterations;++i)legacy(inputs);
            const auto middle=std::chrono::steady_clock::now();
            for(unsigned i=0;i<iterations;++i)triangle(inputs[0],inputs[1],inputs[2]);
            const auto end=std::chrono::steady_clock::now();
            std::printf("cpu-clip-benchmark: crossing=%u triangles=%u legacy=%.3fms bounded=%.3fms final-vertices=%u\n",crossing,iterations,
                std::chrono::duration<double,std::milli>(middle-start).count(),std::chrono::duration<double,std::milli>(end-middle).count(),captured_count);
        }
    }
private:
    std::array<Vertex,8> captured{};unsigned captured_count{};
    void raster(const Vertex* vertices,unsigned count)override{
        check(count<=captured.size(),"Clipped triangle fits bounded polygon");
        captured_count=count;std::memcpy(captured.data(),vertices,count*sizeof(Vertex));
    }
    [[gnu::noinline]] void legacy(const std::array<Vertex,3>& vertices){
        std::vector<Vertex> poly(vertices.begin(),vertices.end());
        auto lerpv=[](const Vertex& p,const Vertex& q,float t){Vertex r;
            for(unsigned k=0;k<4;++k)r.pos[k]=p.pos[k]+(q.pos[k]-p.pos[k])*t;
            for(unsigned k=0;k<2;++k)for(unsigned c=0;c<4;++c)r.d[k][c]=p.d[k][c]+(q.d[k][c]-p.d[k][c])*t;
            for(unsigned k=0;k<8;++k)for(unsigned c=0;c<4;++c)r.t[k][c]=p.t[k][c]+(q.t[k][c]-p.t[k][c])*t;
            r.fog=p.fog+(q.fog-p.fog)*t;return r;};
        for(int plane=0;plane<2;++plane){std::vector<Vertex> out;
            auto dist=[&](const Vertex& v){return plane==0?v.pos[2]:v.pos[3]-v.pos[2];};
            for(std::size_t k=0;k<poly.size();++k){const auto& p=poly[k];const auto& q=poly[(k+1)%poly.size()];
                const float dp=dist(p),dq=dist(q);
                if(dp>=0.f)out.push_back(p);
                if((dp>=0.f)!=(dq>=0.f))out.push_back(lerpv(p,q,dp/(dp-dq)));}
            poly.swap(out);if(poly.size()<3)return;
        }
        for(const auto& v:poly)if(!(v.pos[3]>1e-6f))return;
        raster(poly.data(),unsigned(poly.size()));
    }
};
