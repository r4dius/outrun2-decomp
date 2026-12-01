#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace outrun::render::vulkan {
// All recovered blobs are void functions with the same register globals. Only
// OpFunctionCall targets change: instruction sizes, types and result IDs stay
// intact. The driver sees the selected call graph before its inlining pass.
struct ShaderTemplate {
    const std::uint32_t* words; std::size_t word_count;
    const std::uint32_t* functions; std::size_t function_count;
    const std::uint32_t* calls; std::size_t call_count;
    std::uint32_t noop;
    unsigned repeats{1};
};
// Full-rate fragment invocations alone can still receive pixel-center
// varyings. The cutout SSAA variant needs Sample interpolation as well.
// Decorate only explicitly located, non-flat fragment inputs; descriptors,
// built-ins and the original/off/coverage modules remain unchanged.
inline std::vector<std::uint32_t> sample_interpolated_shader(const std::uint32_t* source,std::size_t count){
    if(count<5||source[0]!=0x07230203u)throw std::runtime_error("Invalid SPIR-V sample shader");
    std::vector<std::uint8_t> flags(source[3]);
    std::size_t types=count;bool capability=false;
    for(std::size_t at=5;at<count;){
        const auto length=source[at]>>16,op=source[at]&65535u;
        if(!length||length>count-at)throw std::runtime_error("Invalid SPIR-V instruction");
        if(op==17&&length==2&&source[at+1]==35)capability=true; // SampleRateShading
        if(op==19&&types==count)types=at; // OpTypeVoid: annotations precede types
        if(op==71&&length>=3){const auto id=source[at+1],decoration=source[at+2];
            if(id>=flags.size())throw std::runtime_error("Invalid SPIR-V decoration ID");
            if(decoration==30)flags[id]|=1; // Location
            if(decoration==11||decoration==14||decoration==17)flags[id]|=4; // BuiltIn, Flat, Sample
        }
        if(op==59&&length>=4&&source[at+3]==1){ // OpVariable, Input
            const auto id=source[at+2];if(id>=flags.size())throw std::runtime_error("Invalid SPIR-V input ID");flags[id]|=2;
        }
        at+=length;
    }
    if(types==count)throw std::runtime_error("SPIR-V shader has no type section");
    std::vector<std::uint32_t> words;words.reserve(count+flags.size()*3+2);
    words.insert(words.end(),source,source+5);
    if(!capability){words.push_back((2u<<16)|17u);words.push_back(35);}
    words.insert(words.end(),source+5,source+types);
    for(std::uint32_t id=0;id<flags.size();++id)if(flags[id]==3){
        words.push_back((3u<<16)|71u);words.push_back(id);words.push_back(17); // OpDecorate Sample
    }
    words.insert(words.end(),source+types,source+count);return words;
}
inline std::vector<std::uint32_t> link_shader(const ShaderTemplate& source,
                                             const std::int32_t* program,std::size_t count){
    if(!source.repeats||source.call_count%source.repeats||count>source.call_count/source.repeats)throw std::runtime_error("Shader instruction list exceeds link slots");
    std::vector<std::uint32_t> words(source.words,source.words+source.word_count);
    for(std::size_t i=0;i<source.call_count;++i){
        const auto offset=source.calls[i];
        if(offset<3||offset>=words.size()||words[offset-3]!=((4u<<16)|57u))
            throw std::runtime_error("Invalid SPIR-V link slot");
        const auto slot=i%(source.call_count/source.repeats);
        const auto blob=slot<count?program[slot]:-1;
        words[offset]=blob>=0&&std::size_t(blob)<source.function_count&&source.functions[blob]?
            source.functions[blob]:source.noop;
    }
    return words;
}
}
