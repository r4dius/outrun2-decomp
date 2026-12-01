#include "packed_int8_dot.hlsli"
RWStructuredBuffer<uint4> values : register(u0);
[numthreads(64,1,1)]
void main(uint3 tid : SV_DispatchThreadID){
    if(tid.x>=131072u)return;
    uint4 v=values[tid.x];
    v.w=asuint(or2_signed_byte_dot(v.x,v.y,asint(v.z)));
    values[tid.x]=v;
}
