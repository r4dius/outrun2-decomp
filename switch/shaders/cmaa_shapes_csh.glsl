#version 460
// Generated/adapted from Intel CMAA2; see third_party/README.md.
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2018, Intel Corporation
//
// Licensed under the Apache License, Version 2.0 ( the "License" );
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// 
// http://www.apache.org/licenses/LICENSE-2.0
// 
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Conservative Morphological Anti-Aliasing, version: 2.3
//
// Author(s):       Filip Strugar (filip.strugar@intel.com)
//
// More info:       https://github.com/GameTechDev/CMAA2
//
// Please see https://github.com/GameTechDev/CMAA2/README.md for additional information and a basic integration guide.
//
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


#if defined(GL_EXT_control_flow_attributes)
#extension GL_EXT_control_flow_attributes : require
#define SPIRV_CROSS_FLATTEN [[flatten]]
#define SPIRV_CROSS_BRANCH [[dont_flatten]]
#define SPIRV_CROSS_UNROLL [[unroll]]
#define SPIRV_CROSS_LOOP [[dont_unroll]]
#else
#define SPIRV_CROSS_FLATTEN
#define SPIRV_CROSS_BRANCH
#define SPIRV_CROSS_UNROLL
#define SPIRV_CROSS_LOOP
#endif
layout(local_size_x = 128, local_size_y = 1, local_size_z = 1) in;

layout(binding = 6, std430) buffer g_workingControlBuffer
{
    uint _data[];
} g_workingControlBuffer_1;

layout(binding = 4, std430) buffer g_workingDeferredBlendItemList
{
    uvec2 _data[];
} g_workingDeferredBlendItemList_1;

layout(binding = 3, std430) buffer g_workingDeferredBlendLocationList
{
    uint _data[];
} g_workingDeferredBlendLocationList_1;

layout(binding = 2, std430) buffer g_workingShapeCandidates
{
    uint _data[];
} g_workingShapeCandidates_1;

layout(binding = 5, r32ui) uniform uimage2D g_workingDeferredBlendItemListHeads;
layout(binding = 1, r8ui) uniform readonly uimage2D g_workingEdges;
layout(binding=0) uniform sampler2D SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler;

shared uint g_groupSharedBlendItemCount;
shared uvec2 g_groupSharedBlendItems[768];


vec4 or2Fetch(sampler2D t,ivec2 p,int level){
    return texelFetch(t,clamp(p,ivec2(0),textureSize(t,level)-1),level);
}
vec4 or2FetchOffset(sampler2D t,ivec2 p,int level,ivec2 offset){return or2Fetch(t,p+offset,level);}

void main()
{
    if (gl_LocalInvocationID.x == 0u)
    {
        g_groupSharedBlendItemCount = 0u;
    }
    barrier();
    if (gl_GlobalInvocationID.x < g_workingControlBuffer_1._data[3])
    {
        uint _1748 = g_workingShapeCandidates_1._data[gl_GlobalInvocationID.x];
        uvec2 _1753 = uvec2(_1748 >> uint(18), _1748 & 16383u);
        ivec2 _1590 = ivec2(_1753);
        ivec2 _1591 = ivec2(0);
        uint _2106 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1590.x + _1591.x) / 2u, uint(_1590.y + _1591.y)))).x >> ((uint(_1590.x + _1591.x) % 2u) * 4u);
        vec4 _2109;
        _2109.x = float((_2106 & 1u) != 0u);
        _2109.y = float((_2106 & 2u) != 0u);
        _2109.z = float((_2106 & 4u) != 0u);
        _2109.w = float((_2106 & 8u) != 0u);
        ivec2 _1596 = ivec2(_1753);
        ivec2 _1597 = ivec2(-1, 0);
        uint _2165 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1596.x + _1597.x) / 2u, uint(_1596.y + _1597.y)))).x >> ((uint(_1596.x + _1597.x) % 2u) * 4u);
        vec4 _2168;
        _2168.x = float((_2165 & 1u) != 0u);
        _2168.y = float((_2165 & 2u) != 0u);
        _2168.z = float((_2165 & 4u) != 0u);
        _2168.w = float((_2165 & 8u) != 0u);
        ivec2 _1601 = ivec2(_1753);
        ivec2 _1602 = ivec2(1, 0);
        uint _2224 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1601.x + _1602.x) / 2u, uint(_1601.y + _1602.y)))).x >> ((uint(_1601.x + _1602.x) % 2u) * 4u);
        vec4 _2227;
        _2227.x = float((_2224 & 1u) != 0u);
        _2227.y = float((_2224 & 2u) != 0u);
        _2227.z = float((_2224 & 4u) != 0u);
        _2227.w = float((_2224 & 8u) != 0u);
        ivec2 _1606 = ivec2(_1753);
        ivec2 _1607 = ivec2(0, 1);
        uint _2283 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1606.x + _1607.x) / 2u, uint(_1606.y + _1607.y)))).x >> ((uint(_1606.x + _1607.x) % 2u) * 4u);
        vec4 _2286;
        _2286.x = float((_2283 & 1u) != 0u);
        _2286.y = float((_2283 & 2u) != 0u);
        _2286.z = float((_2283 & 4u) != 0u);
        _2286.w = float((_2283 & 8u) != 0u);
        ivec2 _1611 = ivec2(_1753);
        ivec2 _1612 = ivec2(0, -1);
        uint _2342 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1611.x + _1612.x) / 2u, uint(_1611.y + _1612.y)))).x >> ((uint(_1611.x + _1612.x) % 2u) * 4u);
        vec4 _2345;
        _2345.x = float((_2342 & 1u) != 0u);
        _2345.y = float((_2342 & 2u) != 0u);
        _2345.z = float((_2342 & 4u) != 0u);
        _2345.w = float((_2342 & 8u) != 0u);
        vec4 _1616 = _2109;
        vec4 _1617 = _2168;
        vec4 _1618 = _2227;
        vec4 _1619 = _2345;
        vec4 _1620 = _2286;
        float _3890;
        float _3891;
        float _3892;
        float _3893;
        float _3894;
        if (dot(_2109, vec4(1.0)) == 2.0)
        {
            _3894 = _1616.y + (0.89999997615814208984375 * (((_1616.z * _1618.y) * (1.0 - _1619.z)) + ((_1616.x * _1617.y) * (1.0 - _1619.x))));
            _3893 = _1616.x + (0.89999997615814208984375 * (((_1616.y * _1619.x) * (1.0 - _1617.y)) + ((_1616.w * _1620.x) * (1.0 - _1617.w))));
            _3892 = _1616.w + (0.89999997615814208984375 * (((_1616.x * _1617.w) * (1.0 - _1620.x)) + ((_1616.z * _1618.w) * (1.0 - _1620.z))));
            _3891 = _1616.z + (0.89999997615814208984375 * (((_1616.w * _1620.z) * (1.0 - _1618.w)) + ((_1616.y * _1619.z) * (1.0 - _1618.y))));
            _3890 = 0.07500000298023223876953125;
        }
        else
        {
            _3894 = _1616.y;
            _3893 = _1616.x;
            _3892 = _1616.w;
            _3891 = _1616.z;
            _3890 = 0.100000001490116119384765625;
        }
        vec4 _2533 = vec4(_3891, _3892, _3893, _3894) * (_3890 * clamp(1.2999999523162841796875 - (dot(((_2168.zyw + _2227.xyw) + _2345.xzw) + _2286.xyz, vec3(1.0)) * 0.100000001490116119384765625), 0.0, 1.0));
        vec4 _1615 = _2533;
        vec3 _1800 = or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1753), 0).xy, 0).xyz * (1.0 - dot(_2533, vec4(1.0)));
        vec3 _3895;
        SPIRV_CROSS_FLATTEN
        if (_1615.x > 0.0)
        {
            _3895 = _1800 + (or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1753), 0).xy, 0, ivec2(-1, 0)).xyz * _1615.x);
        }
        else
        {
            _3895 = _1800;
        }
        vec3 _3896;
        SPIRV_CROSS_FLATTEN
        if (_1615.y > 0.0)
        {
            _3896 = _3895 + (or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1753), 0).xy, 0, ivec2(0, -1)).xyz * _1615.y);
        }
        else
        {
            _3896 = _3895;
        }
        vec3 _3897;
        SPIRV_CROSS_FLATTEN
        if (_1615.z > 0.0)
        {
            _3897 = _3896 + (or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1753), 0).xy, 0, ivec2(1, 0)).xyz * _1615.z);
        }
        else
        {
            _3897 = _3896;
        }
        vec3 _3898;
        SPIRV_CROSS_FLATTEN
        if (_1615.w > 0.0)
        {
            _3898 = _3897 + (or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1753), 0).xy, 0, ivec2(0, 1)).xyz * _1615.w);
        }
        else
        {
            _3898 = _3897;
        }
        uvec2 _1643 = _1753;
        do
        {
            uvec2 _2635 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if (any(greaterThanEqual(_1753, uvec2(_2635.x, _2635.y))))
            {
                break;
            }
            uint _2670 = atomicAdd(g_workingControlBuffer_1._data[12], 1);
            if (_2670 >= g_workingControlBuffer_1._data[2])
            {
                uint _2680 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                break;
            }
            uvec2 _2683 = _1753 / uvec2(2u);
            uvec2 _2642 = _2683;
            uint _2708 = imageAtomicExchange(g_workingDeferredBlendItemListHeads, ivec2(_2683), _2670 | ((((_1643.y % 2u) * 2u) + (_1643.x % 2u)) << uint(30)));
            vec3 _2743 = clamp(_3898, vec3(0.0), vec3(1.99999988079071044921875));
            g_workingDeferredBlendItemList_1._data[_2670] = uvec2(_2708, ((((packHalf2x16(vec2(_2743.x, 0.0)) + 4u) >> uint(3)) & 2047u) | (((packHalf2x16(vec2(_2743.y, 0.0)) + 4u) << uint(8)) & 4192256u)) | (((packHalf2x16(vec2(_2743.z, 0.0)) + 8u) << uint(18)) & 4290772992u));
            if (_2708 == 4294967295u)
            {
                uint _2720 = atomicAdd(g_workingControlBuffer_1._data[8], 1);
                if (_2720 < g_workingControlBuffer_1._data[1])
                {
                    g_workingDeferredBlendLocationList_1._data[_2720] = (_2642.x << uint(16)) | _2642.y;
                }
                else
                {
                    uint _2739 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            break;
        } while(false);
        ivec2 _1652 = ivec2(_1753);
        ivec2 _1653 = ivec2(2, 0);
        uint _2813 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1652.x + _1653.x) / 2u, uint(_1652.y + _1653.y)))).x >> ((uint(_1652.x + _1653.x) % 2u) * 4u);
        vec4 _2816;
        _2816.x = float((_2813 & 1u) != 0u);
        _2816.y = float((_2813 & 2u) != 0u);
        _2816.z = float((_2813 & 4u) != 0u);
        _2816.w = float((_2813 & 8u) != 0u);
        vec4 _1658 = _2109;
        vec4 _1659 = _2168;
        vec4 _1660 = _2227;
        vec4 _1661 = _2816;
        float _2875 = ((_1658.x * _1658.y) * _1660.w) * (((2.0 + (_1659.y + _1661.w)) - (_1658.w + _1660.y)) - (0.699999988079071044921875 * (((_1661.y + _1659.w) + _1658.z) + _1660.x)));
        float _2910 = ((_1658.x * _1658.w) * _1660.y) * (((2.0 + (_1659.w + _1661.y)) - (_1658.y + _1660.w)) - (0.699999988079071044921875 * (((_1661.w + _1659.y) + _1658.z) + _1660.x)));
        float _1881 = max(_2875, _2910);
        bool _3904;
        if (_1881 > 0.0)
        {
            _3904 = _2875 > _2910;
        }
        else
        {
            _3904 = false;
        }
        ivec2 _1668 = ivec2(_1753);
        ivec2 _1669 = ivec2(0, -2);
        uint _2943 = imageLoad(g_workingEdges, ivec2(uvec2(uint(_1668.x + _1669.x) / 2u, uint(_1668.y + _1669.y)))).x >> ((uint(_1668.x + _1669.x) % 2u) * 4u);
        vec4 _2946;
        _2946.x = float((_2943 & 1u) != 0u);
        _2946.y = float((_2943 & 2u) != 0u);
        _2946.z = float((_2943 & 4u) != 0u);
        _2946.w = float((_2943 & 8u) != 0u);
        vec4 _1672 = _2109.wxyz;
        vec4 _1673 = _2286.wxyz;
        vec4 _1674 = _2345.wxyz;
        vec4 _1675 = _2946.wxyz;
        float _3005 = ((_1672.x * _1672.y) * _1674.w) * (((2.0 + (_1673.y + _1675.w)) - (_1672.w + _1674.y)) - (0.699999988079071044921875 * (((_1675.y + _1673.w) + _1672.z) + _1674.x)));
        float _3040 = ((_1672.x * _1672.w) * _1674.y) * (((2.0 + (_1673.w + _1675.y)) - (_1672.y + _1674.w)) - (0.699999988079071044921875 * (((_1675.w + _1673.y) + _1672.z) + _1674.x)));
        float _1909 = max(_3005, _3040);
        float _3900;
        bool _3901;
        bool _3903;
        if (_1909 > _1881)
        {
            _3903 = _3005 > _3040;
            _3901 = false;
            _3900 = _1909;
        }
        else
        {
            _3903 = _3904;
            _3901 = true;
            _3900 = _1881;
        }
        if (_3900 > 0.0)
        {
            float _1925 = floor(clamp(4.0 - _3900, 0.0, 3.0));
            vec2 _1928 = mix(vec2(0.0, -1.0), vec2(1.0, 0.0), bvec2(_3901));
            uint _3905;
            uint _3906;
            if (_3901)
            {
                _3906 = 2u;
                _3905 = 8u;
            }
            else
            {
                _3906 = 1u;
                _3905 = 4u;
            }
            uint _3907;
            uint _3908;
            if (_3903)
            {
                _3908 = _3905;
                _3907 = _3906;
            }
            else
            {
                _3908 = _3906;
                _3907 = _3905;
            }
            bool _3097;
            bool _3104;
            float _3108;
            float _3112;
            float _3909 = 1.0;
            float _3910 = 1.0;
            bool _3911 = true;
            bool _3912 = true;
            SPIRV_CROSS_LOOP
            for (;;)
            {
                ivec2 _3051 = ivec2(vec2(_1753) - (_1928 * _3909));
                ivec2 _3052 = ivec2(0);
                ivec2 _3055 = ivec2(vec2(_1753) + (_1928 * (_3910 + 1.0)));
                ivec2 _3056 = ivec2(0);
                _3097 = _3911 && ((((imageLoad(g_workingEdges, ivec2(uvec2(uint(_3051.x + _3052.x) / 2u, uint(_3051.y + _3052.y)))).x >> ((uint(_3051.x + _3052.x) % 2u) * 4u)) & 15u) & _3907) == _3907);
                _3104 = _3912 && ((((imageLoad(g_workingEdges, ivec2(uvec2(uint(_3055.x + _3056.x) / 2u, uint(_3055.y + _3056.y)))).x >> ((uint(_3055.x + _3056.x) % 2u) * 4u)) & 15u) & _3908) == _3908);
                _3108 = _3909 + float(_3097);
                _3112 = _3910 + float(_3104);
                float _3913;
                if ((!_3097) && (!_3104))
                {
                    _3913 = 86.0;
                }
                else
                {
                    _3913 = max(_3112, _3108);
                }
                if (_3913 >= min(86.0, (1.25 * min(_3112, _3108)) - 0.25))
                {
                    break;
                }
                _3912 = _3104;
                _3911 = _3097;
                _3910 = _3112;
                _3909 = _3108;
                continue;
            }
            float _1939 = _3108 - _1925;
            float _1942 = _3112 - _1925;
            if ((_1939 + _1942) >= 5.0)
            {
                uvec2 _1687 = _1753;
                bool _3926;
                do
                {
                    float _3230 = 0.2199999988079071044921875 * mod(_1939, 2.0);
                    float _3240 = clamp(((_1939 + _1942) - _1925) * 0.1500000059604644775390625, 0.0, 1.0);
                    float _3244 = floor((_1939 + 1.0) * 0.5);
                    float _3246 = 1.0 - _3244;
                    float _3250 = floor((_1942 + 1.0) * 0.5);
                    uint _3255 = uint((_3250 - _3246) + 1.0);
                    uint _3257 = atomicAdd(g_groupSharedBlendItemCount, _3255);
                    if ((_3257 + _3255) > 768u)
                    {
                        _3926 = false;
                        break;
                    }
                    float _3273 = 1.0 / ((((_3250 - _3246) + 1.0) - _3230) - (0.2199999988079071044921875 * mod(_1942, 2.0)));
                    float _3277 = (-0.5) + (_3244 - _3230);
                    uint _3288 = (_1687.x << uint(18)) | _1687.y;
                    uint _3296 = uint((_3901 ? int(0x80000000) : 0) | (_3903 ? 1073741824 : 0));
                    uint _3350;
                    ivec2 _3224;
                    float _3924 = _3246;
                    uint _3925 = _3257;
                    for (; _3924 <= _3250; _3925 = _3350, _3924 += 1.0)
                    {
                        bool _3310 = _3924 > 0.0;
                        _3224.x = int(_3288);
                        _3224.y = int(((_3296 | (uint(_3924 + 256.0) << uint(20))) | (uint(_3310 ? 255.0 : 257.0) << uint(10))) | uint((clamp((((_3273 * (_3924 + _3277)) * (_3310 ? (-1.0) : 1.0)) + float(_3310)) * _3240, 0.0, 1.0) * 1023.0) + 0.5));
                        _3350 = _3925 + uint(1);
                        g_groupSharedBlendItems[_3925] = uvec2(_3224);
                    }
                    _3926 = true;
                    break;
                } while(false);
                if (!_3926)
                {
                    vec2 _3391 = mix(vec2(-1.0, 0.0), vec2(0.0, -1.0), bvec2(_3901));
                    vec2 _3939;
                    if (_3903)
                    {
                        _3939 = -_3391;
                    }
                    else
                    {
                        _3939 = _3391;
                    }
                    float _3399 = 0.2199999988079071044921875 * mod(_1939, 2.0);
                    float _3409 = clamp(((_1939 + _1942) - _1925) * 0.1500000059604644775390625, 0.0, 1.0);
                    float _3413 = floor((_1939 + 1.0) * 0.5);
                    float _3415 = 1.0 - _3413;
                    float _3419 = floor((_1942 + 1.0) * 0.5);
                    float _3429 = 1.0 / ((((_3419 - _3415) + 1.0) - _3399) - (0.2199999988079071044921875 * mod(_1942, 2.0)));
                    float _3433 = (-0.5) + (_3413 - _3399);
                    for (float _3931 = _3415; _3931 <= _3419; _3931 += 1.0)
                    {
                        bool _3449 = _3931 > 0.0;
                        float _3453 = _3449 ? (-1.0) : 1.0;
                        vec2 _3471 = vec2(_1753) + (_1928 * _3931);
                        uvec2 _3493 = uvec2(_3471);
                        uvec2 _3384 = _3493;
                        do
                        {
                            uvec2 _3542 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
                            if (any(greaterThanEqual(_3493, uvec2(_3542.x, _3542.y))))
                            {
                                break;
                            }
                            uint _3577 = atomicAdd(g_workingControlBuffer_1._data[12], 1);
                            if (_3577 >= g_workingControlBuffer_1._data[2])
                            {
                                uint _3587 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                                break;
                            }
                            uvec2 _3590 = _3493 / uvec2(2u);
                            uvec2 _3549 = _3590;
                            uint _3615 = imageAtomicExchange(g_workingDeferredBlendItemListHeads, ivec2(_3590), _3577 | (((((_3384.y % 2u) * 2u) + (_3384.x % 2u)) << uint(30)) | 67108864u));
                            vec3 _3650 = clamp(mix(or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(uvec2(_3471)), 0).xy, 0).xyz, or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(uvec2(_3471 + (_3939 * vec2(_3453)))), 0).xy, 0).xyz, vec3((((_3429 * (_3931 + _3433)) * _3453) + float(_3449)) * _3409)), vec3(0.0), vec3(1.99999988079071044921875));
                            g_workingDeferredBlendItemList_1._data[_3577] = uvec2(_3615, ((((packHalf2x16(vec2(_3650.x, 0.0)) + 4u) >> uint(3)) & 2047u) | (((packHalf2x16(vec2(_3650.y, 0.0)) + 4u) << uint(8)) & 4192256u)) | (((packHalf2x16(vec2(_3650.z, 0.0)) + 8u) << uint(18)) & 4290772992u));
                            if (_3615 == 4294967295u)
                            {
                                uint _3627 = atomicAdd(g_workingControlBuffer_1._data[8], 1);
                                if (_3627 < g_workingControlBuffer_1._data[1])
                                {
                                    g_workingDeferredBlendLocationList_1._data[_3627] = (_3549.x << uint(16)) | _3549.y;
                                }
                                else
                                {
                                    uint _3646 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                                }
                            }
                            break;
                        } while(false);
                    }
                }
            }
        }
    }
    barrier();
    uint _1979 = ((min(768u, g_groupSharedBlendItemCount) + 127u) - gl_LocalInvocationID.x) / 128u;
    for (uint _3932 = 0u; _3932 < _1979; _3932++)
    {
        uvec2 _1707 = g_groupSharedBlendItems[(_3932 * 128u) + gl_LocalInvocationID.x];
        bool _2005 = ((_1707.y >> uint(31)) & 1u) != 0u;
        vec2 _2033 = mix(vec2(-1.0, 0.0), vec2(0.0, -1.0), bvec2(_2005));
        vec2 _3933;
        if (((_1707.y >> uint(30)) & 1u) != 0u)
        {
            _3933 = -_2033;
        }
        else
        {
            _3933 = _2033;
        }
        uvec2 _2045 = uvec2(vec2(uvec2(_1707.x >> uint(18), _1707.x & 16383u)) + (mix(vec2(0.0, -1.0), vec2(1.0, 0.0), bvec2(_2005)) * (float((_1707.y >> uint(20)) & 1023u) - 256.0)));
        uvec2 _1727 = _2045;
        do
        {
            uvec2 _3729 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if (any(greaterThanEqual(_2045, uvec2(_3729.x, _3729.y))))
            {
                break;
            }
            uint _3764 = atomicAdd(g_workingControlBuffer_1._data[12], 1);
            if (_3764 >= g_workingControlBuffer_1._data[2])
            {
                uint _3774 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                break;
            }
            uvec2 _3777 = _2045 / uvec2(2u);
            uvec2 _3736 = _3777;
            uint _3802 = imageAtomicExchange(g_workingDeferredBlendItemListHeads, ivec2(_3777), _3764 | (((((_1727.y % 2u) * 2u) + (_1727.x % 2u)) << uint(30)) | 67108864u));
            vec3 _3837 = clamp(mix(or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_2045), 0).xy, 0).xyz, or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(uvec2(vec2(_2045) + (_3933 * vec2(float((_1707.y >> uint(10)) & 1023u) - 256.0)))), 0).xy, 0).xyz, vec3(float(_1707.y & 1023u) * 0.000977517105638980865478515625)), vec3(0.0), vec3(1.99999988079071044921875));
            g_workingDeferredBlendItemList_1._data[_3764] = uvec2(_3802, ((((packHalf2x16(vec2(_3837.x, 0.0)) + 4u) >> uint(3)) & 2047u) | (((packHalf2x16(vec2(_3837.y, 0.0)) + 4u) << uint(8)) & 4192256u)) | (((packHalf2x16(vec2(_3837.z, 0.0)) + 8u) << uint(18)) & 4290772992u));
            if (_3802 == 4294967295u)
            {
                uint _3814 = atomicAdd(g_workingControlBuffer_1._data[8], 1);
                if (_3814 < g_workingControlBuffer_1._data[1])
                {
                    g_workingDeferredBlendLocationList_1._data[_3814] = (_3736.x << uint(16)) | _3736.y;
                }
                else
                {
                    uint _3833 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            break;
        } while(false);
    }
}

