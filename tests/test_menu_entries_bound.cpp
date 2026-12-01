// Every value row of every authored menu page (all platforms) binds to a setting: an unbound id
// throws "Unbound authored menu entry" when its page opens (the Interface page crashed in a race,
// 2026-11-29, after the MENU WRAP row was renamed).
#include "enhancements/menu_runtime.hpp"
#include <cstdio>
int main(){
#if OR2_ENHANCEMENTS
    const auto unbound=outrun::enhancements::menu_unbound_entries();
    for(const auto& id:unbound)std::fprintf(stderr,"unbound menu entry: %s\n",id.c_str());
    std::printf("menu entries bound: %zu unbound\n",unbound.size());
    return unbound.empty()?0:1;
#else
    return 0;
#endif
}
