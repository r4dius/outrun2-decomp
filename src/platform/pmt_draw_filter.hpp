#pragma once
// Development-only isolation of real PMT submissions. IDs are the same bank,
// object, node and material indices used by the offline track viewer.
#include "system/dev_hooks.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace outrun::platform {
struct PmtDrawFilter {
    using Rule=std::array<long long,5>;
    std::vector<Rule> rules;std::atomic<unsigned long long> skipped{};
    const char* variable;
    explicit PmtDrawFilter(const char* key="OR2_PMT_SKIP"):variable(key){
        if constexpr(!DevSwitches)return;
        const char* value=std::getenv(variable);if(!value||!*value)return;
        std::istringstream input(value);std::string part;
        while(std::getline(input,part,';')){
            std::istringstream fields(part);std::string field;Rule rule{};unsigned n=0;
            while(std::getline(fields,field,':')){
                if(n>=rule.size())throw std::runtime_error("OR2_PMT_SKIP expects bank:object:node:material:pass");
                std::size_t end{};const auto number=field=="*"?-1:std::stoll(field,&end,0);
                if(field!="*"&&(end!=field.size()||number<0||number>0xffffffffll))throw std::runtime_error("Invalid OR2_PMT_SKIP index");
                rule[n++]=number;
            }
            if(n!=rule.size())throw std::runtime_error("OR2_PMT_SKIP expects five fields");
            rules.push_back(rule);
        }
        std::fprintf(stderr,"[pmt-filter] %s=%s (development isolation only)\n",variable,value);
    }
    ~PmtDrawFilter(){if(!rules.empty())std::fprintf(stderr,"[pmt-filter] %s matched %llu material submissions\n",variable,skipped.load());}
    bool skip(const std::array<unsigned,5>& ids){
        for(const auto& rule:rules){bool matches=true;for(unsigned k=0;k<ids.size();++k)matches&=rule[k]<0||rule[k]==ids[k];
            if(matches){++skipped;return true;}}
        return false;
    }
};
inline bool pmt_draw_filtered(unsigned bank,unsigned object,unsigned node,unsigned material,unsigned pass){
    if constexpr(!DevSwitches)return false;
    static PmtDrawFilter filter;
    return !filter.rules.empty()&&filter.skip({bank,object,node,material,pass});
}
inline bool pmt_draw_trace_matches(unsigned bank,unsigned object,unsigned node,unsigned material,unsigned pass){
    static PmtDrawFilter filter("OR2_PMT_MATCH");
    return filter.rules.empty()||filter.skip({bank,object,node,material,pass});
}
}
