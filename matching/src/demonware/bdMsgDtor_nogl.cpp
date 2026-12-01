// flags: /O2 /Ob1 /Gy
// DemonWare message header destructor: only restores the base vtable (shared with the game's
// identical message class).
#include "matching.h"

extern void *g_5eb7b8[];

struct Msg_433760
{
    void *m_vtable;

    ~Msg_433760();
};

Msg_433760::~Msg_433760()
{
    m_vtable = g_5eb7b8;
}

struct Base_4380a0
{
    virtual ~Base_4380a0();
};

Base_4380a0::~Base_4380a0()
{
}
