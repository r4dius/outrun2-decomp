// flags: /O2 /Ob1 /Gy /arch:SSE
// Base constructors compiled without whole program optimisation.
#include "matching.h"

struct B_48f910
{
    __declspec(dllexport) B_48f910();
    virtual ~B_48f910()
    {
    }

    int f4;
    int f8;
    int fc;
    int f10;
};

B_48f910::B_48f910()
{
    f4 = 0;
    f8 = 0;
    fc = -1;
    f10 = 0;
}
