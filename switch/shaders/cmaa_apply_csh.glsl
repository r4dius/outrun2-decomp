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


layout(local_size_x = 4, local_size_y = 32, local_size_z = 1) in;

const ivec2 _140[4] = ivec2[](ivec2(0), ivec2(1, 0), ivec2(0, 1), ivec2(1));

layout(binding = 6, std430) buffer g_workingControlBuffer
{
    uint _data[];
} g_workingControlBuffer_1;

layout(binding = 3, std430) buffer g_workingDeferredBlendLocationList
{
    uint _data[];
} g_workingDeferredBlendLocationList_1;

layout(binding = 4, std430) buffer g_workingDeferredBlendItemList
{
    uvec2 _data[];
} g_workingDeferredBlendItemList_1;

layout(binding = 0, rgba8) uniform writeonly image2D g_inoutColorWriteonly;
layout(binding = 5, r32ui) uniform readonly uimage2D g_workingDeferredBlendItemListHeads;


vec4 or2Fetch(sampler2D t,ivec2 p,int level){
    return texelFetch(t,clamp(p,ivec2(0),textureSize(t,level)-1),level);
}
vec4 or2FetchOffset(sampler2D t,ivec2 p,int level,ivec2 offset){return or2Fetch(t,p+offset,level);}

void main()
{
    do
    {
        if (gl_GlobalInvocationID.y >= g_workingControlBuffer_1._data[3])
        {
            break;
        }
        uvec2 _342 = uvec2(g_workingDeferredBlendLocationList_1._data[gl_GlobalInvocationID.y] >> uint(16), g_workingDeferredBlendLocationList_1._data[gl_GlobalInvocationID.y] & 65535u);
        uvec4 _353 = imageLoad(g_workingDeferredBlendItemListHeads, ivec2(_342));
        uint _354 = _353.x;
        vec4 _309 = vec4(0.0);
        uint _378;
        for (uint _467 = _354, _468 = 0u; (_467 != 4294967295u) && (_468 < 32u); _468++, _467 = _378)
        {
            uvec2 _314 = g_workingDeferredBlendItemList_1._data[_467 & 67108863u];
            _378 = _314.x;
            if (((_467 >> uint(30)) & 3u) == gl_LocalInvocationID.x)
            {
                float _389 = (((_467 >> uint(26)) & 1u) != 0u) ? 1.7999999523162841796875 : 0.800000011920928955078125;
                _309 += vec4(vec3(unpackHalf2x16((_314.y << uint(3)) & 16376u).x, unpackHalf2x16((_314.y >> uint(8)) & 16376u).x, unpackHalf2x16((_314.y >> uint(18)) & 16368u).x) * _389, _389);
            }
        }
        if (_309.w == 0.0)
        {
            break;
        }
        vec4 _318 = _309;
        float _412 = _318.w;
        vec3 _416 = _309.xyz / vec3(_412);
        _318.x = _416.x;
        _318.y = _416.y;
        _318.z = _416.z;
        imageStore(g_inoutColorWriteonly, ivec2((_342 * uvec2(2u)) + uvec2(_140[gl_LocalInvocationID.x])), vec4(_318.xyz, 0.0));
        break;
    } while(false);
}

