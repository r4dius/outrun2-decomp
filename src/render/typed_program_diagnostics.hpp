#pragma once

#include "render/typed_renderer.hpp"
#include "render/native_model_parameters.hpp"
#include <cstdio>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <tuple>

namespace outrun::render::typed {

// Text form of the program key inputs, consumed by the shader catalogue tools.
inline std::string authored_program_descriptor(const MaterialDesc& material, unsigned cube_mask) {
    const auto& vertex = material.model_function.vertex;
    const auto& pixel = material.model_function.pixel;
    std::ostringstream descriptor;
    descriptor << unsigned(material.program) << " v " << unsigned(vertex.family) << ' '
               << unsigned(vertex.function) << ' ' << vertex.configuration << ' '
               << vertex.arcade_lighting << ' ' << vertex.double_side_fix << " p " << unsigned(pixel.count);
    for (unsigned k = 0; k < pixel.count && k < pixel.instructions.size(); ++k) {
        const auto& instruction = pixel.instructions[k];
        descriptor << ' ' << instruction.colour_operation << ' ' << instruction.colour_arguments
                   << ' ' << instruction.alpha_operation << ' ' << instruction.alpha_arguments
                   << ' ' << unsigned(instruction.constant_layer);
    }
    descriptor << ' ' << unsigned(pixel.texture_mask) << ' ' << unsigned(pixel.fixed_function)
               << ' ' << pixel.extended_precision << ' ' << pixel.glow << ' ' << pixel.restore_light_range
               << ' ' << pixel.arcade_lighting << " a " << material.raster.alpha_test << " c " << cube_mask;
    return descriptor.str();
}

// Coverage of commands that reached a backend recorder. Index counts do not
// measure visible fragments or GPU execution time.
class ModelProgramCensus {
    struct Counts {
        std::uint64_t draws{}, indices{}, fog_free{}, near{}, alpha_test{}, zero_reference{}, blend{};
    };
    // Layer, back-buffer target, exact resolved catalogue key.
    std::map<std::tuple<unsigned,bool,std::uint32_t>,Counts> rows_;
    // Exact pixel state of each draw: resolved key, alpha function as the programs read it (power_alpha.w: D3DCMP,
    // 8 = no test), effective fog mode (fog_params.x when the material is fogged, else 0), near glass / part style.
    std::map<std::tuple<std::uint32_t,unsigned,unsigned,bool>,std::pair<std::uint64_t,std::uint64_t>> states_;
    mutable std::mutex mutex_;
public:
    void record(const PassDesc& pass,const PassBlock& state,bool back,std::uint32_t program,
                const Draw& draw,const Instance& instance,const MaterialDesc& material){
        const auto& raster=material.raster;
        const bool zero=raster.alpha_test&&raster.alpha_comparison==Compare::GreaterEqual&&
            native_model_alpha_reference(material,state.reflection_alpha)==0u;
        std::lock_guard lock(mutex_);
        auto& counters=rows_[{pass.diagnostic_layer,back,program}];
        ++counters.draws;
        counters.indices+=draw.index_count;
        counters.fog_free+=!state.fog.enabled||!material.variant.fog;
        counters.near+=instance.style.near_glass||instance.style.near_part;
        counters.alpha_test+=raster.alpha_test;
        counters.zero_reference+=zero;
        counters.blend+=raster.blend;
        const unsigned alpha=raster.alpha_test?unsigned(raster.alpha_comparison)+1u:8u;
        const unsigned fog=!state.fog.enabled||!material.variant.fog?0u:
            state.fog.mode!=FogMode::None?unsigned(state.fog.mode):4u;
        auto& s=states_[{program,alpha,fog,instance.style.near_glass||instance.style.near_part}];
        ++s.first;s.second+=draw.index_count;
    }

    void report(std::FILE* stream,const char* backend) const {
        std::lock_guard lock(mutex_);
        const auto count=[](std::uint64_t value){return static_cast<unsigned long long>(value);};
        for(const auto& [key,row]:rows_){
            const auto [layer,back,program]=key;
            std::fprintf(stream,"[typed model programs] backend=%s layer=%u target=%s key=%08x draws=%llu indices=%llu "
                "fog-free=%llu near=%llu alpha-test=%llu alpha-zero=%llu blend=%llu\n",
                backend,layer,back?"back":"offscreen",unsigned(program),count(row.draws),count(row.indices),
                count(row.fog_free),count(row.near),count(row.alpha_test),count(row.zero_reference),count(row.blend));
        }
        for(const auto& [key,row]:states_){
            const auto [program,alpha,fog,near]=key;
            std::fprintf(stream,"[typed model states] backend=%s key=%08x alpha=%u fog=%u near=%u draws=%llu indices=%llu\n",
                backend,unsigned(program),alpha,fog,unsigned(near),count(row.first),count(row.second));
        }
    }
};

}
