// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Lobby player record reset.
#include "matching.h"

struct Ref_435c70
{
    virtual ~Ref_435c70();
    int refs;
};

struct RefPtr_435c70
{
    Ref_435c70 *p;

    RefPtr_435c70()
    {
        p = 0;
    }
    ~RefPtr_435c70()
    {
        Ref_435c70 *q = p;
        if (q && --q->refs == 0)
        {
            delete p;
            p = 0;
        }
    }
};

struct Base_5276b0
{
    Base_5276b0();
    virtual ~Base_5276b0();

    char pad4[0x14];
};

struct Stats_627c78 : Base_5276b0
{
    char pad18[0xc];
    int f24;
    char pad28[0x24];
    int f40[13];

    Stats_627c78()
    {
        f24 = 0;
        f40[0] = 0;
        f40[1] = 0;
        f40[2] = 0;
        f40[3] = 0;
        f40[4] = 0;
        f40[5] = 0;
        f40[6] = 0;
        f40[7] = 0;
        f40[8] = 0;
        f40[9] = 0;
        f40[10] = 0;
        f40[11] = 0;
        f40[12] = 0;
    }
    virtual ~Stats_627c78();
};

struct Rec_435c70
{
    RefPtr_435c70 ref;
    int f4;
    int f8;
    Stats_627c78 stats;
    int f8c;
    int f90;
    int f94;
    int f98;
    int f9c;
    int fa0;
    int fa4;

    Rec_435c70();
    ~Rec_435c70();
};

Rec_435c70::Rec_435c70()
{
}

struct Player_435b90
{
    char pad0[0xac];
    Rec_435c70 *rec;

    void FUN_435b90();
};

void Player_435b90::FUN_435b90()
{
    delete rec;
    rec = new Rec_435c70;
    rec->f4 = 0;
    rec->f8 = 0;
    rec->f8c = 0;
    rec->f94 = 0;
    rec->f98 = 0;
    rec->fa0 = 0;
    rec->fa4 = 0;
    rec->f9c = 0;
    rec->f90 = 0;
}
KEEP_METHOD(void, Player_435b90, FUN_435b90, ())
