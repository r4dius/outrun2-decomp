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


layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

layout(binding = 6, std430) buffer g_workingControlBuffer
{
    uint _data[];
} g_workingControlBuffer_1;

layout(binding = 7, std430) buffer g_workingExecuteIndirectBuffer
{
    uint _data[];
} g_workingExecuteIndirectBuffer_1;


vec4 or2Fetch(sampler2D t,ivec2 p,int level){
    return texelFetch(t,clamp(p,ivec2(0),textureSize(t,level)-1),level);
}
vec4 or2FetchOffset(sampler2D t,ivec2 p,int level,ivec2 offset){return or2Fetch(t,p+offset,level);}

void main()
{
    if (gl_WorkGroupID.x == 1u)
    {
        uint _192 = g_workingControlBuffer_1._data[4];
        uint _195 = g_workingControlBuffer_1._data[0];
        uint _198 = min(_192, _195);
        g_workingExecuteIndirectBuffer_1._data[0] = (_198 + 127u) / 128u;
        g_workingExecuteIndirectBuffer_1._data[1] = 1u;
        g_workingExecuteIndirectBuffer_1._data[2] = 1u;
        g_workingControlBuffer_1._data[3] = _198;
    }
    else
    {
        if (gl_WorkGroupID.y == 1u)
        {
            uint _223 = g_workingControlBuffer_1._data[8];
            uint _226 = g_workingControlBuffer_1._data[1];
            uint _229 = min(_223, _226);
            g_workingExecuteIndirectBuffer_1._data[0] = 1u;
            g_workingExecuteIndirectBuffer_1._data[1] = (_229 + 31u) / 32u;
            g_workingExecuteIndirectBuffer_1._data[2] = 1u;
            g_workingControlBuffer_1._data[3] = _229;
            g_workingControlBuffer_1._data[4] = 0u;
            g_workingControlBuffer_1._data[8] = 0u;
            g_workingControlBuffer_1._data[12] = 0u;
        }
    }
}

