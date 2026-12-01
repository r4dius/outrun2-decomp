// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// m3 network packet readers (exception handling for the by-value reader reference).
#include "matching.h"

struct Bits_m3gse
{
    virtual ~Bits_m3gse();
    int refs;

    char FUN_523580(int kind);
    char FUN_523300(void *out, int bits);
    char FUN_52b9f0(char *out, int n);
};

struct BitsRef_m3gse
{
    Bits_m3gse *p;

    BitsRef_m3gse(const BitsRef_m3gse &o) : p(o.p)
    {
        if (p)
            p->refs++;
    }
    ~BitsRef_m3gse()
    {
        if (p && --p->refs == 0)
            delete p;
    }
};

static __forceinline char GetInt_m3gse(Bits_m3gse *s, int *v)
{
    char ok;
    if (s->FUN_523580(7) && s->FUN_523300(v, 32))
        ok = 1;
    else
        ok = 0;
    return ok;
}

struct Packet_m3gs
{
    char pad0[0x24];
    int f24;
    char name[0x11];
    char addr[0x13];
    int vals[13];

    char FUN_5278c0(BitsRef_m3gse s);
    char FUN_432060(BitsRef_m3gse s);
};

// NONMATCHING: EXE materialises each inlined readInt result (mov al,1 / xor al,al / test al,al); 3052 threads the jumps
char Packet_m3gs::FUN_432060(BitsRef_m3gse s)
{
    char ok = 0;
    if (!FUN_5278c0(s))
        goto done;
    if (!GetInt_m3gse(s.p, &f24))
        goto done;
    if (!s.p->FUN_52b9f0(name, 16))
        goto done;
    if (!s.p->FUN_52b9f0(addr, 16))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[0]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[1]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[2]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[3]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[4]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[5]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[6]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[7]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[8]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[9]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[10]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[11]))
        goto done;
    if (!GetInt_m3gse(s.p, &vals[12]))
        goto done;
    ok = 1;
done:
    return ok;
}

KEEP_METHOD(char, Packet_m3gs, FUN_432060, (BitsRef_m3gse))
