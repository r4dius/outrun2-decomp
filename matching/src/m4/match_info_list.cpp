// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
#include <new>
// Custom match making info and the fixed array that holds them.

struct C_5eb5d0
{
    C_5eb5d0();
    virtual ~C_5eb5d0();
    static void operator delete(void *p);

    char pad4[0x20];
};

struct C_627c78 : C_5eb5d0
{
    __declspec(dllexport) C_627c78();
    virtual ~C_627c78();
    static void operator delete(void *p);

    int track;
    char hostName[17];
    char lobbyName[17];
    int settings[13];
};

C_627c78::C_627c78()
{
    track = 0;
    settings[0] = 0;
    settings[1] = 0;
    settings[2] = 0;
    settings[3] = 0;
    settings[4] = 0;
    settings[5] = 0;
    settings[6] = 0;
    settings[7] = 0;
    settings[8] = 0;
    settings[9] = 0;
    settings[10] = 0;
    settings[11] = 0;
    settings[12] = 0;
}

struct C_5272b0
{
    C_5272b0();
    virtual ~C_5272b0();
};

struct C_627fb8 : C_5272b0
{
    C_627fb8();
    static void operator delete(void *p);

    int count;
    C_627c78 items[50];
};

C_627fb8::C_627fb8()
    : count(0)
{
}

struct Counted_437af0
{
    virtual ~Counted_437af0();
    int refs;
};

template <class T>
struct Ref_437af0
{
    T *p;

    Ref_437af0(const Ref_437af0 &other)
        : p(other.p)
    {
        if (p)
            p->refs++;
    }
    ~Ref_437af0()
    {
        if (p && --p->refs == 0)
            delete p;
    }
};

struct Info_435990 : C_5eb5d0
{
    Info_435990()
    {
        track = 0;
        settings[0] = 0;
        settings[1] = 0;
        settings[2] = 0;
        settings[3] = 0;
        settings[4] = 0;
        settings[5] = 0;
        settings[6] = 0;
        settings[7] = 0;
        settings[8] = 0;
        settings[9] = 0;
        settings[10] = 0;
        settings[11] = 0;
        settings[12] = 0;
    }
    virtual ~Info_435990()
    {
    }
    virtual void FUN_431e80(void *buffer);
    virtual bool FUN_432060(Ref_437af0<Counted_437af0> buffer);

    int track;
    char hostName[17];
    char lobbyName[17];
    int settings[13];
};

struct C_627fb0 : C_5272b0
{
    Info_435990 info;
    bool ready;

    C_627fb0();
    static void operator delete(void *p);
    bool FUN_437af0(unsigned int size, Ref_437af0<Counted_437af0> buffer);
};

bool C_627fb0::FUN_437af0(unsigned int size, Ref_437af0<Counted_437af0> buffer)
{
    if (size > 0)
        ready = info.FUN_432060(buffer);
    return ready;
}
KEEP_METHOD(bool, C_627fb0, FUN_437af0, (unsigned int, Ref_437af0<Counted_437af0>))

C_627fb0::C_627fb0()
{
    ready = 0;
}

void matching_local_627fb0()
{
    C_627fb0 holder;
}

struct Entry_437280
{
    static void operator delete(void *p);

    int value;
};

struct List_437280
{
    Entry_437280 *first;
    Entry_437280 *last;
    Entry_437280 *end;

    void FUN_437a00(Entry_437280 *from, Entry_437280 *to);

    ~List_437280()
    {
        FUN_437a00(first, end);
        delete first;
        first = 0;
        end = 0;
        last = 0;
    }
};

struct C_627eec : C_5272b0
{
    List_437280 list;

    ~C_627eec();
    static void operator delete(void *p);
};

C_627eec::~C_627eec()
{
}
