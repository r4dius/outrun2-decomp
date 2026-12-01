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
layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

vec2 _2425;

layout(binding = 6, std430) buffer g_workingControlBuffer
{
    uint _data[];
} g_workingControlBuffer_1;

layout(binding = 2, std430) buffer g_workingShapeCandidates
{
    uint _data[];
} g_workingShapeCandidates_1;

layout(binding = 5, r32ui) uniform writeonly uimage2D g_workingDeferredBlendItemListHeads;
layout(binding = 1, r8ui) uniform writeonly uimage2D g_workingEdges;
layout(binding=0) uniform sampler2D SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler;

shared vec4 g_groupShared2x2FracEdgesH[256];
shared vec4 g_groupShared2x2FracEdgesV[256];


vec4 or2Fetch(sampler2D t,ivec2 p,int level){
    return texelFetch(t,clamp(p,ivec2(0),textureSize(t,level)-1),level);
}
vec4 or2FetchOffset(sampler2D t,ivec2 p,int level,ivec2 offset){return or2Fetch(t,p+offset,level);}

void main()
{
    uvec2 _1073 = (((gl_WorkGroupID.xy * uvec2(14u)) + gl_LocalInvocationID.xy) - uvec2(1u)) * uvec2(2u);
    uvec2 _941 = _1073;
    uint _1079 = gl_LocalInvocationID.x + (gl_LocalInvocationID.y * 16u);
    bool _1094 = !any(bvec4(gl_LocalInvocationID.x == 15u, gl_LocalInvocationID.x == 0u, gl_LocalInvocationID.y == 15u, gl_LocalInvocationID.y == 0u));
    uvec4 _944 = uvec4(0u);
    float _951[8];
    _951[0u] = dot(sqrt(or2Fetch(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[1u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(1, 0)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[2u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(2, 0)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[3u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(0, 1)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[4u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(1)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[5u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(2, 1)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[6u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(0, 2)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    _951[7u] = dot(sqrt(or2FetchOffset(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, ivec3(ivec2(_1073), 0).xy, 0, ivec2(1, 2)).xyz), vec3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
    float _956[8] = _951;
    vec2 _1566;
    _1566.x = abs(_956[0] - _956[1]);
    _1566.y = abs(_956[0] - _956[3]);
    vec2 _1601 = _1566;
    vec2 _953 = _1601;
    float _960[8] = _951;
    vec2 _1602;
    _1602.x = abs(_960[1] - _960[2]);
    _1602.y = abs(_960[1] - _960[4]);
    vec2 _1637 = _1602;
    vec2 _957 = _1637;
    float _964[8] = _951;
    vec2 _1638;
    _1638.x = abs(_964[3] - _964[4]);
    _1638.y = abs(_964[3] - _964[6]);
    vec2 _1673 = _1638;
    vec2 _961 = _1673;
    float _968[8] = _951;
    vec2 _1674;
    _1674.x = abs(_968[4] - _968[5]);
    _1674.y = abs(_968[4] - _968[7]);
    vec2 _1709 = _1674;
    vec2 _965 = _1709;
    g_groupShared2x2FracEdgesV[_1079] = vec4(_953.x, _957.x, _961.x, _965.x);
    g_groupShared2x2FracEdgesH[_1079] = vec4(_953.y, _957.y, _961.y, _965.y);
    barrier();
    SPIRV_CROSS_BRANCH
    if (_1094)
    {
        vec2 _969 = g_groupShared2x2FracEdgesH[_1079 - 16u].zw;
        vec2 _970 = g_groupShared2x2FracEdgesV[_1079 - 1u].yw;
        SPIRV_CROSS_BRANCH
        if (any(notEqual((vec4(_1601, _1637) + vec4(_1673, _1709)) + vec4(_969.x, _969.y, _970.x, _970.y), vec4(0.0))))
        {
            imageStore(g_workingDeferredBlendItemListHeads, ivec2(_1073 / uvec2(2u)), uvec4(4294967295u));
            uint _1199 = _1079 - 17u;
            vec4 _1710 = g_groupShared2x2FracEdgesH[_1199];
            vec2 _981;
            _981.y = _1710.w;
            vec4 _1711 = g_groupShared2x2FracEdgesV[_1199];
            _981.x = _1711.w;
            uint _1207 = _1079 - 16u;
            vec4 _1743 = g_groupShared2x2FracEdgesH[_1207];
            vec2 _985;
            _985.y = _1743.z;
            vec2 _986;
            _986.y = _1743.w;
            vec4 _1744 = g_groupShared2x2FracEdgesV[_1207];
            _985.x = _1744.z;
            _986.x = _1744.w;
            vec2 _2394 = _985;
            vec2 _2404 = _986;
            uint _1217 = _1079 + 4294967281u;
            vec4 _1776 = g_groupShared2x2FracEdgesH[_1217];
            vec2 _990;
            _990.y = _1776.z;
            vec4 _1777 = g_groupShared2x2FracEdgesV[_1217];
            _990.x = _1777.z;
            uint _1225 = _1079 - 1u;
            vec4 _1809 = g_groupShared2x2FracEdgesH[_1225];
            vec2 _994;
            _994.y = _1809.y;
            vec2 _996;
            _996.y = _1809.w;
            vec4 _1810 = g_groupShared2x2FracEdgesV[_1225];
            _994.x = _1810.y;
            _996.x = _1810.w;
            vec2 _2384 = _994;
            vec2 _2385 = _996;
            uint _1234 = _1079 + 1u;
            vec4 _1842 = g_groupShared2x2FracEdgesH[_1234];
            vec2 _998;
            _998.y = _1842.x;
            vec2 _1000;
            _1000.y = _1842.z;
            vec4 _1843 = g_groupShared2x2FracEdgesV[_1234];
            _998.x = _1843.x;
            _1000.x = _1843.z;
            uint _1244 = _1079 + 15u;
            vec4 _1875 = g_groupShared2x2FracEdgesH[_1244];
            vec2 _1004;
            _1004.y = _1875.y;
            vec4 _1876 = g_groupShared2x2FracEdgesV[_1244];
            _1004.x = _1876.y;
            uint _1252 = _1079 + 16u;
            vec4 _1908 = g_groupShared2x2FracEdgesH[_1252];
            vec2 _1008;
            _1008.y = _1908.x;
            vec2 _1009;
            _1009.y = _1908.y;
            vec4 _1909 = g_groupShared2x2FracEdgesV[_1252];
            _1008.x = _1909.x;
            _1009.x = _1909.y;
            _2394.y = _969.x;
            _2404.y = _969.y;
            _2384.x = _970.x;
            _2385.x = _970.y;
            vec2 _2382[4][4] = vec2[][](vec2[](_981, _2384, _2385, _1004), vec2[](_2394, _1601, _1673, _1008), vec2[](_2404, _1637, _1709, _1009), vec2[](_990, _998, _1000, _2425));
            vec2 _1014[4][4] = _2382;
            _969.x = float((_969.x - (max(max(_1014[0][0].x, _1014[1][0].x), max(_1014[0][1].x, _1014[1][1].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1017[4][4] = _2382;
            _969.y = float((_969.y - (max(max(_1017[1][0].x, _1017[2][0].x), max(_1017[1][1].x, _1017[2][1].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1020[4][4] = _2382;
            _970.x = float((_970.x - (max(max(_1020[0][0].y, _1020[0][1].y), max(_1020[1][0].y, _1020[1][1].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1023[4][4] = _2382;
            _970.y = float((_970.y - (max(max(_1023[0][1].y, _1023[0][2].y), max(_1023[1][1].y, _1023[1][2].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1027[4][4] = _2382;
            vec4 _1024[4];
            _1024[0].x = float((_953.x - (max(max(_1027[1][0].y, _1027[1][1].y), max(_1027[2][0].y, _1027[2][1].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1030[4][4] = _2382;
            _1024[0].y = float((_953.y - (max(max(_1030[0][1].x, _1030[1][1].x), max(_1030[0][2].x, _1030[1][2].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1033[4][4] = _2382;
            _1024[1].x = float((_957.x - (max(max(_1033[2][0].y, _1033[2][1].y), max(_1033[3][0].y, _1033[3][1].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1036[4][4] = _2382;
            _1024[1].y = float((_957.y - (max(max(_1036[1][1].x, _1036[2][1].x), max(_1036[1][2].x, _1036[2][2].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1039[4][4] = _2382;
            _1024[2].x = float((_961.x - (max(max(_1039[1][1].y, _1039[1][2].y), max(_1039[2][1].y, _1039[2][2].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1042[4][4] = _2382;
            _1024[2].y = float((_961.y - (max(max(_1042[0][2].x, _1042[1][2].x), max(_1042[0][3].x, _1042[1][3].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1045[4][4] = _2382;
            _1024[3].x = float((_965.x - (max(max(_1045[2][1].y, _1045[2][2].y), max(_1045[3][1].y, _1045[3][2].y)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            vec2 _1048[4][4] = _2382;
            _1024[3].y = float((_965.y - (max(max(_1048[1][2].x, _1048[2][2].x), max(_1048[1][3].x, _1048[2][3].x)) * 0.100000001490116119384765625)) > 0.100000001490116119384765625);
            _1024[0].z = _970.x;
            _1024[1].z = _1024[0].x;
            _1024[2].z = _970.y;
            _1024[3].z = _1024[2].x;
            _1024[0].w = _969.x;
            _1024[1].w = _969.y;
            _1024[2].w = _1024[0].y;
            _1024[3].w = _1024[1].y;
            uvec2 _1050[4] = uvec2[](uvec2(0u), uvec2(1u, 0u), uvec2(0u, 1u), uvec2(1u));
            uvec2 _1421 = _1073 + _1050[0u];
            uvec2 _1049 = _1421;
            vec4 _1051 = _1024[0u];
            uvec2 _1053 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if ((((((_1051.x * _1051.y) + (_1051.y * _1051.z)) + (_1051.z * _1051.w)) + (_1051.w * _1051.x)) != 0.0) && all(lessThan(_1421, uvec2(_1053.x, _1053.y))))
            {
                uint _1466 = atomicAdd(g_workingControlBuffer_1._data[4], 1);
                if (_1466 < g_workingControlBuffer_1._data[0])
                {
                    g_workingShapeCandidates_1._data[_1466] = (_1049.x << uint(18)) | _1049.y;
                }
                else
                {
                    uint _1488 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            _944.x = uint(dot(_1024[0u], vec4(1.0, 2.0, 4.0, 8.0)));
            _1050 = uvec2[](uvec2(0u), uvec2(1u, 0u), uvec2(0u, 1u), uvec2(1u));
            uvec2 _2441 = _1073 + _1050[1u];
            _1049 = _2441;
            _1051 = _1024[1u];
            _1053 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if ((((((_1051.x * _1051.y) + (_1051.y * _1051.z)) + (_1051.z * _1051.w)) + (_1051.w * _1051.x)) != 0.0) && all(lessThan(_2441, uvec2(_1053.x, _1053.y))))
            {
                uint _2481 = atomicAdd(g_workingControlBuffer_1._data[4], 1);
                if (_2481 < g_workingControlBuffer_1._data[0])
                {
                    g_workingShapeCandidates_1._data[_2481] = (_1049.x << uint(18)) | _1049.y;
                }
                else
                {
                    uint _2489 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            _944.y = uint(dot(_1024[1u], vec4(1.0, 2.0, 4.0, 8.0)));
            _1050 = uvec2[](uvec2(0u), uvec2(1u, 0u), uvec2(0u, 1u), uvec2(1u));
            uvec2 _2514 = _1073 + _1050[2u];
            _1049 = _2514;
            _1051 = _1024[2u];
            _1053 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if ((((((_1051.x * _1051.y) + (_1051.y * _1051.z)) + (_1051.z * _1051.w)) + (_1051.w * _1051.x)) != 0.0) && all(lessThan(_2514, uvec2(_1053.x, _1053.y))))
            {
                uint _2554 = atomicAdd(g_workingControlBuffer_1._data[4], 1);
                if (_2554 < g_workingControlBuffer_1._data[0])
                {
                    g_workingShapeCandidates_1._data[_2554] = (_1049.x << uint(18)) | _1049.y;
                }
                else
                {
                    uint _2562 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            _944.z = uint(dot(_1024[2u], vec4(1.0, 2.0, 4.0, 8.0)));
            _1050 = uvec2[](uvec2(0u), uvec2(1u, 0u), uvec2(0u, 1u), uvec2(1u));
            uvec2 _2587 = _1073 + _1050[3u];
            _1049 = _2587;
            _1051 = _1024[3u];
            _1053 = uvec2(textureSize(SPIRV_Cross_Combinedg_inoutColorReadonlySPIRV_Cross_DummySampler, 0));
            if ((((((_1051.x * _1051.y) + (_1051.y * _1051.z)) + (_1051.z * _1051.w)) + (_1051.w * _1051.x)) != 0.0) && all(lessThan(_2587, uvec2(_1053.x, _1053.y))))
            {
                uint _2627 = atomicAdd(g_workingControlBuffer_1._data[4], 1);
                if (_2627 < g_workingControlBuffer_1._data[0])
                {
                    g_workingShapeCandidates_1._data[_2627] = (_1049.x << uint(18)) | _1049.y;
                }
                else
                {
                    uint _2635 = atomicAdd(g_workingControlBuffer_1._data[13], 1);
                }
            }
            _944.w = uint(dot(_1024[3u], vec4(1.0, 2.0, 4.0, 8.0)));
        }
    }
    SPIRV_CROSS_BRANCH
    if (_1094)
    {
        imageStore(g_workingEdges, ivec2(int(_941.x / 2u), int(_941.y)), uvec4((_944.y << uint(4)) | _944.x));
        imageStore(g_workingEdges, ivec2(int(_941.x / 2u), int(_941.y + 1u)), uvec4((_944.w << uint(4)) | _944.z));
    }
}

