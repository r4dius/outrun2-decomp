#include "system/port_fault.hpp"
#include <cstdlib>
int main(){
    std::atexit([]{
        if(outrun::platform::port_fault_total()!=2u)std::abort();
        outrun::platform::port_fault_summary(stderr);
    });
    outrun::platform::port_fault("exit-fixture",17,"expected synthetic diagnostic");
    outrun::platform::port_fault("exit-fixture",17,"expected synthetic diagnostic");
}
