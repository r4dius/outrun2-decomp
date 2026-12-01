// Network lobby room state reset.
#include "matching.h"

struct Conn_433b80
{
    void FUN_525f80();
};

struct Deletable_433b80
{
    virtual ~Deletable_433b80();
};

struct Base_48f900
{
    void FUN_48f900();
};

struct Room_433b80 : Base_48f900
{
    char pad0[0x3d8];
    Conn_433b80 *c3d8;
    Deletable_433b80 *p3dc;
    char pad3e0[0x12d0];
    int f16b0;
    char b16b4;
    char pad16b5[3];
    int f16b8;
    int f16bc;
    int f16c0;
    int f16c4;
    int f16c8;
    char b16cc;
    char b16cd;
    char b16ce;
    char b16cf;
    int f16d0;
    Conn_433b80 *c16d4;
    Conn_433b80 *c16d8;
    int f16dc;
    int f16e0;
    char b16e4;

    void FUN_433b80();
};

void Room_433b80::FUN_433b80()
{
    f16d0 = 0;
    b16cc = 0;
    b16cd = 0;
    b16ce = 0;
    b16b4 = 0;
    b16e4 = 0;
    b16cf = 0;
    f16b0 = 0;
    f16dc = 0;
    f16e0 = 0;
    f16b8 = 0;
    f16bc = 0;
    f16c4 = 0;
    f16c0 = 0;
    f16c8 = 0;
    if (c16d4)
    {
        c16d4->FUN_525f80();
        c16d4 = 0;
    }
    if (c3d8)
    {
        c3d8->FUN_525f80();
        c3d8 = 0;
    }
    if (c16d8)
    {
        c16d8->FUN_525f80();
        c16d8 = 0;
    }
    if (p3dc)
    {
        delete p3dc;
        p3dc = 0;
    }
    FUN_48f900();
}
KEEP_METHOD(void, Room_433b80, FUN_433b80, ())
