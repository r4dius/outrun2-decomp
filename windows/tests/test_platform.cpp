// Windows port checks that need no game data: every generated HLSL program
// (tools/generate_hlsl_shaders.py) compiles for shader model 4.1 (Direct3D 11)
// and the temporal-upscaling variants for shader model 5.0 (Direct3D 12),
// and WARP offers the Direct3D 11 and Direct3D 12 feature levels the port asks for.
#include "pc_hlsl_shaders.hpp"
#include "fxaa_hlsl.hpp"
#include "d3d12_shader_id.hpp"   // d3d12::bytecode_id
#include <windows.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstring>
#include <string>
using Microsoft::WRL::ComPtr;
namespace {
int failures=0;
void expect(bool ok,const std::string& what){if(!ok){std::fprintf(stderr,"FAIL: %s\n",what.c_str());++failures;}}
bool compiles(const char* name,const char* source,const char* entry,const char* target){
    ComPtr<ID3DBlob> code,errors;
    std::printf("Compiling %s %s %s\n",name,entry,target);std::fflush(stdout);
    const HRESULT hr=D3DCompile(source,std::strlen(source),name,nullptr,nullptr,entry,target,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
    if(FAILED(hr)&&errors)std::fprintf(stderr,"%s %s: %s\n",name,entry,static_cast<const char*>(errors->GetBufferPointer()));
    return SUCCEEDED(hr)&&code&&code->GetBufferSize()>0;
}
}
int main(){
    namespace hlsl=outrun::render::hlsl;
    const struct {const char* name;const char* source;} programs[]{{"ffp",hlsl::ffp},{"ps11",hlsl::ps11},{"ps14",hlsl::ps14},{"fxaa",hlsl::fxaa}};
    for(const auto& p:programs){
        expect(compiles(p.name,p.source,"vs_main","vs_4_1"),std::string(p.name)+" vertex program");
        expect(compiles(p.name,p.source,"ps_main","ps_4_1"),std::string(p.name)+" pixel program");
    }
    const struct {const char* name;const char* source;} sampled[]{{"ffp_ss",hlsl::ffp_ss},{"ps11_ss",hlsl::ps11_ss},{"ps14_ss",hlsl::ps14_ss}};
    for(const auto& p:sampled)expect(compiles(p.name,p.source,"ps_main","ps_4_1"),std::string(p.name)+" sample-interpolated pixel program");
    // The Direct3D 12 device's temporal targets (colour, motion, depth, reactivity).
    // vs_native_fsr is specialised per program by the device: its uber form takes minutes.
    const struct {const char* name;const char* source;} temporal[]{{"ffp_fsr",hlsl::ffp_fsr},{"ps11_fsr",hlsl::ps11_fsr},{"ps14_fsr",hlsl::ps14_fsr}};
    for(const auto& p:temporal){
        expect(compiles(p.name,p.source,"vs_main","vs_5_0"),std::string(p.name)+" vertex program");
        expect(compiles(p.name,p.source,"ps_main","ps_5_0"),std::string(p.name)+" pixel program");
    }
    expect(std::strstr(hlsl::vs_native_fsr,"float4 C[512];float4 P[4];")!=nullptr,"vs_native_fsr constant layout");
    // The Direct3D 12 pipeline keys name a shader by its bytecode: a blob freed, then another of other
    // contents (most often at the same address), named apart; the same contents named alike.
    {auto blob=[](const char* text){ComPtr<ID3DBlob> b;D3DCreateBlob(std::strlen(text),&b);std::memcpy(b->GetBufferPointer(),text,std::strlen(text));return b;};
     auto a=blob("shader A bytecode");const auto id_a=outrun::render::d3d12::bytecode_id(a.Get());a.Reset();
     auto b=blob("shader B bytecode");const auto id_b=outrun::render::d3d12::bytecode_id(b.Get());
     auto c=blob("shader A bytecode");
     expect(id_a!=id_b,"a new blob of other bytecode has another pipeline key name");
     expect(outrun::render::d3d12::bytecode_id(c.Get())==id_a,"the same bytecode has the same pipeline key name");
     expect(outrun::render::d3d12::bytecode_id(nullptr)==0,"no blob: 0");}
    // The feature levels the port asks for are available on WARP (no GPU needed).
    const D3D_FEATURE_LEVEL levels[]{D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1};
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;D3D_FEATURE_LEVEL got{};
    expect(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,levels,2,D3D11_SDK_VERSION,&device,&got,&context)),"WARP device");
    expect(got>=D3D_FEATURE_LEVEL_10_1,"feature level 10.1");
    ComPtr<IDXGIFactory4> factory;ComPtr<IDXGIAdapter> warp;ComPtr<ID3D12Device> device12;
    expect(SUCCEEDED(CreateDXGIFactory2(0,IID_PPV_ARGS(&factory)))&&SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp)))&&
           SUCCEEDED(D3D12CreateDevice(warp.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device12))),"WARP Direct3D 12 device");
    if(failures){std::fprintf(stderr,"%d failure(s)\n",failures);return 1;}
    std::printf("windows platform: %zu HLSL programs compile (%zu temporal), WARP feature level %x, Direct3D 12\n",
                std::size(programs),std::size(temporal),unsigned(got));
    return 0;
}
