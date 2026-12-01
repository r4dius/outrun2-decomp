// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare free UDP port search: bind from the requested port upwards, up to 100 more tries.
#include "matching.h"

struct __declspec(align(8)) C_5653f0
{
    C_5653f0();
    virtual ~C_5653f0();

    bool FUN_565400(const bool blocking);
    void FUN_5655a0(const bool broadcast);
    int FUN_5655e0(const unsigned short port);
    void FUN_565590();

    int m_handle;
};

struct bdPortFinder_52fb40
{
    unsigned short FUN_52fb40(unsigned short port);
};

unsigned short bdPortFinder_52fb40::FUN_52fb40(unsigned short port)
{
    unsigned short current = port;
    unsigned int tries = 100;
    C_5653f0 socket;
    socket.FUN_565400(true);
    socket.FUN_5655a0(false);
    int result = socket.FUN_5655e0(current);
    while (result != 1 && tries--)
    {
        socket.FUN_565590();
        socket.FUN_565400(true);
        socket.FUN_5655a0(false);
        result = socket.FUN_5655e0(++current);
    }
    socket.FUN_565590();
    return tries > 0 ? current : 0;
}
