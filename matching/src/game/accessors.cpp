// Small accessors over game globals.
#include "matching.h"
#include <string.h>
#include <stdlib.h>
#include <new>
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <float.h>

void FUN_4c50f0(float v);
void FUN_4c5100(float v);
void FUN_4c5110();
void FUN_4c50d0();
int FUN_465eb0(int i);

float FUN_449470(float a);

void FUN_40ec60(int v);
int FUN_4551c0(int i);

extern int g_89edb8;
extern int g_836378;
extern int g_8367f4;
extern short g_7d6728;
extern short g_82e7cc;
extern short g_8367bc;
extern unsigned int g_95b270;
extern unsigned int g_7d39f0;
extern unsigned char g_95af3c;
extern unsigned char g_7d33d0;
extern unsigned char g_7f8ef0;
extern signed char g_7c24ca;
extern signed char g_7df10a;

void FUN_40ed60()
{
    g_89edb8++;
}

void FUN_495b60()
{
    g_836378++;
}

void FUN_49acf0()
{
    g_8367f4++;
}

short FUN_452ef0()
{
    return g_7d6728;
}

short FUN_487490()
{
    return g_82e7cc;
}

short FUN_49b2d0()
{
    return g_8367bc;
}

void FUN_4021a0()
{
    g_95b270 &= ~1u;
}

void FUN_4502d0()
{
    g_7d39f0 &= ~0x20u;
}

void FUN_450310()
{
    g_7d39f0 &= ~0x40u;
}

void FUN_4176d0()
{
    g_95af3c = 0;
}

void FUN_44b7a0()
{
    g_7d33d0 = 0;
}

void FUN_465f20()
{
    g_7f8ef0 = 0;
}

int FUN_4537b0()
{
    return g_7c24ca;
}

struct Obj_4412f0
{
    char pad[0x48c];
    char value;

    char FUN_4412f0();
};

char Obj_4412f0::FUN_4412f0()
{
    return value;
}

struct Obj_48caf0
{
    char pad[0x12ac];
    int value;

    float FUN_48caf0();
    float placeholder_48caf0();
};

// FUN_48caf0, FUN_4ed880 and FUN_4ed8a0 live in callees_nogl.cpp. These copies keep this
// module's function layout unchanged: without them LTCG picks other registers in 407c30-4082b0.
float Obj_48caf0::placeholder_48caf0()
{
    return (float)value;
}

long __stdcall FUN_411b40(int, int, int, int)
{
    return 0x80004005L;
}

long __stdcall FUN_411b50(int, int, int)
{
    return 0x80004005L;
}

void FUN_523200(int);

void FUN_433ac0(int value)
{
    FUN_523200(value);
}

KEEP_METHOD(char, Obj_4412f0, FUN_4412f0, ())
KEEP_METHOD(float, Obj_48caf0, placeholder_48caf0, ())
KEEP_FUNCTION(FUN_411b40)
KEEP_FUNCTION(FUN_411b50)

extern int *g_7d30bc;
extern short g_804388;
extern unsigned char g_836374;
extern unsigned char g_836398;
extern signed char g_842850;
extern unsigned char g_84a9fd;
extern unsigned char g_84bcfc;
extern int *g_7a01d0;
extern unsigned int g_7d39f0;
extern char *g_799d18;
extern signed char g_7df10b;
extern short *g_7f2430;
extern unsigned int *g_79f5ec;
extern int *g_799ca0;
extern int *g_7d68ac;
extern int g_8999b8;
extern int g_95aecc;
extern int g_89bd5c;
extern int g_95b214;
extern int g_956bd8;

int FUN_44c2d0()
{
    return *g_7d30bc;
}

int FUN_46c830()
{
    return g_804388;
}

struct Obj_48ca90
{
    char pad[0x36];
    short value;

    int FUN_48ca90();
};

int Obj_48ca90::FUN_48ca90()
{
    return value - 0x25;
}

void FUN_4957e0()
{
    g_836374 = 0;
}

void FUN_495c10()
{
    g_836398 = 1;
}

int FUN_4b7100()
{
    return g_842850;
}

void FUN_4ef430()
{
    g_84bcfc = 1;
}

int FUN_440b80()
{
    return g_7a01d0[1];
}

struct Pair_4461d0
{
    int first;
    int second;
};

struct Obj_4461d0
{
    Pair_4461d0 *items;
    int pad;
    int index;

    int FUN_4461d0();
    int FUN_4461c0();
};

int Obj_4461d0::FUN_4461d0()
{
    return items[index].first;
}

unsigned int FUN_44fe70()
{
    return g_7d39f0 & 1;
}

char FUN_4523d0()
{
    return g_799d18[0x12];
}

int FUN_455c10()
{
    return g_7df10b + 1;
}

short FUN_45c450()
{
    return *g_7f2430;
}

struct Obj_491890
{
    int pad[2];
    int a;
    int pad2;
    int b;

    void FUN_491890();
};

void Obj_491890::FUN_491890()
{
    b = 0;
    a = 0;
}

void FUN_4af560()
{
    *g_79f5ec |= 1;
}

void FUN_4af570()
{
    *g_79f5ec &= ~1u;
}

void FUN_4af580()
{
    *g_79f5ec |= 4;
}

void FUN_4af590()
{
    *g_79f5ec &= ~4u;
}

void FUN_4afb40()
{
    *g_79f5ec |= 8;
}

void FUN_4afb50()
{
    *g_79f5ec &= ~8u;
}

void FUN_4afb70()
{
    *g_79f5ec |= 0x10;
}

void FUN_4afb80()
{
    *g_79f5ec &= ~0x10u;
}

void FUN_4afba0()
{
    *g_79f5ec &= ~2u;
}

int FUN_4b5fc0()
{
    return g_799ca0[4];
}

struct Obj_4f1ce0
{
    int value;

    void FUN_4f1ce0(int v);
};

void Obj_4f1ce0::FUN_4f1ce0(int v)
{
    value = v;
}

int FUN_4f5390()
{
    return g_7d68ac[5];
}

struct Obj_51f570
{
    char pad[0x30];
    char a;
    char b;

    void FUN_51f570();
};

void Obj_51f570::FUN_51f570()
{
    a = 0;
    b = 0;
}

void FUN_4044e0(int v)
{
    g_8999b8 = v;
}

void FUN_406800(int v)
{
    g_95aecc = v;
}

void FUN_429810(int v)
{
    g_95b214 = v;
}

void FUN_42c360(int v)
{
    g_956bd8 = v;
}

int __stdcall FUN_4493b0(float x)
{
    return (int)x;
}

KEEP_METHOD(int, Obj_48ca90, FUN_48ca90, ())
KEEP_METHOD(int, Obj_4461d0, FUN_4461d0, ())
KEEP_METHOD(void, Obj_491890, FUN_491890, ())
KEEP_METHOD(void, Obj_4f1ce0, FUN_4f1ce0, (int))
KEEP_METHOD(void, Obj_51f570, FUN_51f570, ())
KEEP_FUNCTION(FUN_4044e0)
KEEP_FUNCTION(FUN_406800)
KEEP_FUNCTION(FUN_429810)
KEEP_FUNCTION(FUN_42c360)
KEEP_FUNCTION(FUN_4493b0)

extern unsigned short g_8037bc;
extern int g_8999b0;
extern int g_8a8cc4;
extern int g_7d3188;
extern int g_7d2e80;
extern int g_7d2d8c;
extern int g_7de418;
extern int g_800a64;
extern int g_830398;
extern int g_836358;
extern int g_7d38ec;
extern char g_7df110[];
extern int g_7f1938;
extern int g_7de388;
extern int g_7f1994;
extern int g_7f1c64;
extern char *g_79f574;
extern int g_830370;
extern int g_988f44;

struct Obj_4bf500
{
    char pad[0xa];
    unsigned char flags;
};

void FUN_4bf500(Obj_4bf500 *o)
{
    o->flags |= 2;
}

struct Counters_63960c
{
    char pad[0x34];
    short count;
    char pad36[6];
    int total;
    char pad40[0x80];
    int score;
};
extern Counters_63960c *g_63960c;

void FUN_452c50()
{
    g_63960c->count++;
}

short FUN_45c460()
{
    return g_7f2430[1];
}

void FUN_46fab0()
{
    g_8037bc = 0;
}

struct Obj_4f1e70
{
    int pad[2];
    unsigned int flags;

    unsigned int FUN_4f1e70();
};

unsigned int Obj_4f1e70::FUN_4f1e70()
{
    return (flags >> 2) & 1;
}

void FUN_4052b0()
{
    g_8999b0 = 0;
}

void FUN_417f80()
{
    g_8a8cc4 = 0;
}

void FUN_44b7f0()
{
    g_7d3188 = 0;
}

void FUN_44b9c0()
{
    g_7d2e80 = 0x16;
}

void FUN_44b9d0()
{
    g_7d2e80 = 0x17;
}

void FUN_44b9e0()
{
    g_7d2e80 = 0x19;
}

void FUN_44b9f0()
{
    g_7d2e80 = 0x18;
}

void FUN_44c080()
{
    g_7d2d8c = 1;
}

void FUN_456ce0()
{
    g_7de418 = 0;
}

void FUN_46c370()
{
    g_800a64 = 1;
}

void FUN_48b340()
{
    g_830398 = 0;
}

void FUN_496170()
{
    g_836358 = 1;
}

struct Obj_434f60
{
    char pad[0x1c];
    int value;

    int FUN_434f60();
};

int Obj_434f60::FUN_434f60()
{
    return value < 0;
}

struct Obj_445ee0
{
    char pad[0x24];
    char value;

    int FUN_445ee0();
    void FUN_445ef0();
    void FUN_51bfb0();
};

void FUN_49a650();

void FUN_44fe00()
{
    g_7d38ec++;
    FUN_49a650();
}

unsigned int FUN_450130()
{
    return (g_7d39f0 >> 1) & 1;
}

char FUN_455b00(int index)
{
    return g_7df110[index];
}

void FUN_458450()
{
    g_7de388 = g_7f1938;
}

char *FUN_483ec0()
{
    return g_79f574 + 0x140;
}

void FUN_48b200(signed char value)
{
    g_830370 = value;
}

bool FUN_4920c0()
{
    if (g_988f44 == 2)
        return true;
    return false;
}

struct Inner_51c
{
    void FUN_446d90();
    void FUN_4464b0();
    void FUN_4464d0();
};

struct Obj_440ea0
{
    char pad[0x51c];
    Inner_51c inner;

    void FUN_440ea0();
    void FUN_440eb0();
    void FUN_440ec0();
};

void Obj_440ea0::FUN_440ea0()
{
    inner.FUN_446d90();
}

void Obj_440ea0::FUN_440eb0()
{
    inner.FUN_4464b0();
}

void Obj_440ea0::FUN_440ec0()
{
    inner.FUN_4464d0();
}

struct VirtualInner
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Obj_4dd1b0
{
    char pad[0x38];
    VirtualInner inner;

    void FUN_4dd1b0();
    void FUN_4de920();
};

void Obj_4dd1b0::FUN_4dd1b0()
{
    inner.v4();
}

void Obj_4dd1b0::FUN_4de920()
{
    inner.v3();
}

struct Obj_491e60;
extern Obj_491e60 *g_830c08;

struct Obj_491e60
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_491e50(int);
    void FUN_491e60();
};

void Obj_491e60::FUN_491e60()
{
    g_830c08 = this;
    g_830c08->v3();
}

struct Obj_4355f0
{
    char pad[0x20];
    char flag;

    void FUN_4355f0();
    void FUN_491cc0();
};

void Obj_4355f0::FUN_4355f0()
{
    flag = 0;
    FUN_491cc0();
}

KEEP_FUNCTION(FUN_4bf500)
KEEP_METHOD(unsigned int, Obj_4f1e70, FUN_4f1e70, ())
KEEP_METHOD(int, Obj_434f60, FUN_434f60, ())
KEEP_FUNCTION(FUN_455b00)
KEEP_FUNCTION(FUN_48b200)
KEEP_METHOD(void, Obj_440ea0, FUN_440ea0, ())
KEEP_METHOD(void, Obj_440ea0, FUN_440eb0, ())
KEEP_METHOD(void, Obj_440ea0, FUN_440ec0, ())
KEEP_METHOD(void, Obj_4dd1b0, FUN_4dd1b0, ())
KEEP_METHOD(void, Obj_4dd1b0, FUN_4de920, ())
KEEP_METHOD(void, Obj_491e60, FUN_491e60, ())
KEEP_METHOD(void, Obj_4355f0, FUN_4355f0, ())

extern int g_83639c;
extern int g_67ee3c;
extern int g_8447f8;
extern int g_84ce6c;
extern int g_84ce68;
extern int g_850b10;
extern char g_850b04;
extern int g_6a4080[];
extern int g_780208[];
extern int g_7d26a8[];
extern int g_7d38f4[];
extern int g_7d3954[];
extern int g_7d38ac[];
extern int g_7d3a00[];
extern int g_7f2438[];
extern int g_7f244c[];
extern int g_836154[];
extern int g_836178[];
extern char g_5b39f4[];
extern short g_8367bc;

struct Pair_5b2fe0
{
    int first;
    int second;
};
extern Pair_5b2fe0 g_5b2fe0[];
int FUN_46bbe0(int i);

void FUN_496380()
{
    g_83639c = 0;
}

void FUN_498400()
{
    g_67ee3c = 1;
}

void FUN_49ace0()
{
    g_8367f4 = 0;
}

void FUN_4b8e20()
{
    g_8447f8 = 0;
}

void FUN_4ef850()
{
    g_84ce6c = 0;
}

void FUN_4ef860()
{
    g_84ce68 = 0;
}

struct Obj_4eee50
{
    int pad[2];
    int index;

    int FUN_4eee50();
};

int Obj_4eee50::FUN_4eee50()
{
    return g_6a4080[index];
}

struct Obj_4f4580
{
    char pad[0x294];
    unsigned int value;

    void FUN_4f4580();
};

void Obj_4f4580::FUN_4f4580()
{
    value = 0x80000000;
}

bool FUN_4f53a0()
{
    if (g_850b10 == 1)
        return true;
    return false;
}

struct Obj_51f560
{
    char pad[0x30];
    char a;
    char b;

    Obj_51f560 *FUN_51f560();
};

Obj_51f560 *Obj_51f560::FUN_51f560()
{
    a = 0;
    b = 0;
    return this;
}

int FUN_43d4c0(int i)
{
    return g_780208[i];
}

int *FUN_449fa0(int i)
{
    return &g_7d26a8[i];
}

unsigned int FUN_44ff10()
{
    return (g_7d39f0 >> 2) & 1;
}

unsigned int FUN_450160()
{
    return (g_7d39f0 >> 3) & 1;
}

unsigned int FUN_4502c0()
{
    return (g_7d39f0 >> 5) & 1;
}

unsigned int FUN_450300()
{
    return (g_7d39f0 >> 6) & 1;
}

int FUN_450560(int i)
{
    return g_7d38f4[i];
}

int FUN_4505a0(int i)
{
    return g_7d3954[i];
}

int FUN_4506a0(int i)
{
    return g_7d38ac[i];
}

int *FUN_451890(int i)
{
    return &g_7d3a00[i];
}

int FUN_45df90(int i)
{
    return g_7f2438[i];
}

int FUN_45dfa0(int i)
{
    return g_7f244c[i];
}

char FUN_46bd20(signed char i)
{
    return g_5b39f4[i];
}

char FUN_483eb0()
{
    return g_79f574[0x34a];
}

struct Obj_48ca30
{
    char pad[0x34];
    char a;
    char pad2[0xc];
    char b;
    char c;

    void FUN_48ca30();
};

void Obj_48ca30::FUN_48ca30()
{
    a = 0;
    b = 0;
    c = 0;
}

int FUN_495500(int i)
{
    return g_836154[i];
}

int FUN_495510(int i)
{
    return g_836178[i];
}

void FUN_49b2a0(short v)
{
    g_8367bc = v;
}

struct Obj_465250
{
    void FUN_465250();
};

struct Obj_4ee380
{
    char pad[0x4c8];
    Obj_465250 inner;

    void FUN_4ee380();
};

void Obj_4ee380::FUN_4ee380()
{
    inner.FUN_465250();
}

struct Obj_4fe980
{
    char pad[0x6048];
    Obj_465250 inner;

    void FUN_4fe980();
};

void Obj_4fe980::FUN_4fe980()
{
    inner.FUN_465250();
}

struct Obj_51bc30
{
    int pad;
    Obj_465250 inner;

    bool FUN_51bc30();
};

bool Obj_51bc30::FUN_51bc30()
{
    inner.FUN_465250();
    return true;
}

struct Obj_491cc0
{
    char pad[0x14];
    int value;

    void FUN_491cc0();
    void FUN_48f900();
};

void Obj_491cc0::FUN_491cc0()
{
    value = 0;
    FUN_48f900();
}

void __stdcall FUN_4393e8(int, int);

void FUN_40ef00(int v)
{
    FUN_4393e8(v, v);
}

struct Obj_4307b0
{
    void FUN_4307b0();
};

void __stdcall FUN_430770(Obj_4307b0 *o)
{
    o->FUN_4307b0();
}

struct Obj_48d600
{
    void FUN_48d600();
    int FUN_4afe60();
};

int Obj_48d600::FUN_4afe60()
{
    FUN_48d600();
    return 2;
}

KEEP_METHOD(int, Obj_4eee50, FUN_4eee50, ())
KEEP_METHOD(void, Obj_4f4580, FUN_4f4580, ())
KEEP_METHOD(Obj_51f560 *, Obj_51f560, FUN_51f560, ())
KEEP_FUNCTION(FUN_43d4c0)
KEEP_FUNCTION(FUN_449fa0)
KEEP_FUNCTION(FUN_450560)
KEEP_FUNCTION(FUN_4505a0)
KEEP_FUNCTION(FUN_4506a0)
KEEP_FUNCTION(FUN_451890)
KEEP_FUNCTION(FUN_45df90)
KEEP_FUNCTION(FUN_45dfa0)
KEEP_FUNCTION(FUN_46bd20)
KEEP_METHOD(void, Obj_48ca30, FUN_48ca30, ())
KEEP_FUNCTION(FUN_495500)
KEEP_FUNCTION(FUN_495510)
KEEP_FUNCTION(FUN_49b2a0)
KEEP_METHOD(void, Obj_4ee380, FUN_4ee380, ())
KEEP_METHOD(void, Obj_4fe980, FUN_4fe980, ())
KEEP_METHOD(bool, Obj_51bc30, FUN_51bc30, ())
KEEP_METHOD(void, Obj_491cc0, FUN_491cc0, ())
KEEP_FUNCTION(FUN_40ef00)
KEEP_FUNCTION(FUN_430770)
KEEP_METHOD(int, Obj_48d600, FUN_4afe60, ())

struct Singleton_4035f0
{
    int FUN_564c90();
    void FUN_4442a0(int v, int flag);
    void FUN_445160(int v, int flag);
    char FUN_4454b0(int type, int v);
    void FUN_4436c0();
    void FUN_445be0();
    void FUN_442e00();
    void FUN_443e90();
    int FUN_440dc0();
    void FUN_4440f0(int);
    void FUN_441130();
    char FUN_441260();
};
Singleton_4035f0 *FUN_4035f0();

void FUN_49e490()
{
    FUN_4035f0()->FUN_4436c0();
}

void FUN_49e4a0()
{
    FUN_4035f0()->FUN_445be0();
}

void FUN_49e4b0()
{
    FUN_4035f0()->FUN_442e00();
}

void FUN_49e4c0()
{
    FUN_4035f0()->FUN_443e90();
}

extern int g_686260[];
extern int g_5c6b88[];
extern int g_84b920[];
extern int g_6a6ce0[];
extern int g_84d6c0[];
extern int g_6af250[];
extern int g_5e99e8[];

int FUN_4b0100(int i)
{
    return g_686260[i];
}

int FUN_4babe0(int i)
{
    return g_5c6b88[i];
}

int FUN_4ef880(int i)
{
    return g_6a6ce0[i];
}

int FUN_4f0650(int i)
{
    return g_84d6c0[i];
}

int FUN_505390(int i)
{
    return g_6af250[i];
}

int FUN_520990(int i)
{
    return g_5e99e8[i];
}

extern int g_89ede0;
extern int g_89ede8;

void FUN_410670()
{
    g_89ede0 = 0;
    g_89ede8 = 0;
}

struct Block64
{
    char bytes[64];
};
extern Block64 g_95d860[];

Block64 *FUN_411210(int i)
{
    return &g_95d860[i];
}

extern void (*g_753d30)(int);

void FUN_4231d0(int, int value)
{
    g_753d30(value);
}

extern "C" __declspec(dllimport) unsigned long __stdcall ResumeThread(void *thread);
extern void *g_955a5c;

unsigned long FUN_423f30()
{
    return ResumeThread(g_955a5c);
}

struct Global_988dc8
{
    void FUN_454c60(int);
};
extern Global_988dc8 g_988dc8;

void FUN_430690()
{
    g_988dc8.FUN_454c60(1);
}

void FUN_440cc0(int *dst, const int *src)
{
    *dst = *src;
}

struct Obj_440de0
{
    char pad[0xac];
    int ac;
    char pad2[0x21c - 0xb0];
    int a21c;
    char pad3[0x450 - 0x220];
    int a450;
    int a454;
    int pad4;
    int a45c;
    char pad5[0x474 - 0x460];
    int a474;
    char pad6[0x708 - 0x478];
    int a708;

    void FUN_440de0(int v);
    void FUN_446430(int v);
    void FUN_468870(int v);
    void FUN_48ee70(int v);
    void FUN_48eed0(int v);
    void FUN_48ef30(int v);
    void FUN_48ef40(int v);
};

void Obj_440de0::FUN_440de0(int v)
{
    a21c = v;
}

void Obj_440de0::FUN_446430(int v)
{
    ac = v;
}

void Obj_440de0::FUN_468870(int v)
{
    a708 = v;
}

void Obj_440de0::FUN_48ee70(int v)
{
    a450 = v;
}

void Obj_440de0::FUN_48eed0(int v)
{
    a45c = v;
}

void Obj_440de0::FUN_48ef30(int v)
{
    a474 = v;
}

void Obj_440de0::FUN_48ef40(int v)
{
    a454 = v;
}

struct Block1c
{
    char bytes[0x1c];
};
extern Block1c g_7d3a10[];

Block1c *FUN_451880(int i)
{
    return &g_7d3a10[i];
}

struct Block6c
{
    char bytes[0x6c];
};
extern Block6c g_7de427[];

Block6c *FUN_457a20(int i)
{
    return &g_7de427[i];
}

extern int g_64a9e8[];
extern int g_64aa00[];
extern int g_64aa18[];
int FUN_4493c0();

int FUN_45af80()
{
    return g_64a9e8[FUN_4493c0()];
}

int FUN_45af90()
{
    return g_64aa00[FUN_4493c0()];
}

int FUN_45afa0()
{
    return g_64aa18[FUN_4493c0()];
}

struct Global_7f9460
{
    void FUN_482b90(int);
    void FUN_5000e0(int);
    void FUN_4fe290();
    void FUN_481250(int);
    void FUN_481640(int);
    void FUN_482af0(int);
    void FUN_481650(int);
};
extern Global_7f9460 g_7f9460;

void FUN_46c1f0()
{
    g_7f9460.FUN_481250(0);
}

int __cdecl FUN_477310(const void *a, const void *b)
{
    return *(const int *)b - *(const int *)a;
}

struct Block44
{
    char bytes[0x44];
};
extern Block44 g_650500[];

Block44 *FUN_4866c0(int i)
{
    return &g_650500[i];
}

struct Obj_494260
{
    char pad[0x14];
    int a;
    char pad2[0xc];
    int b;

    void FUN_494260();
    void FUN_48f900();
};

void Obj_494260::FUN_494260()
{
    a = 0;
    b = 0;
    FUN_48f900();
}

extern unsigned char g_8367c0[];

int FUN_499ba0(signed char i)
{
    return g_8367c0[i];
}

extern char g_841fa8;
extern char g_841fa9;
extern char g_841ff0;
extern char g_841ff1;

void FUN_4acfb0()
{
    g_841fa8 = 0;
    g_841fa9 = 0;
}

void FUN_4ad190()
{
    g_841ff0 = 0;
    g_841ff1 = 0;
}

int FUN_450320();

int FUN_4b1670()
{
    int v = FUN_450320();
    if (v >= 16)
        v = 0;
    return v;
}

KEEP_FUNCTION(FUN_4b0100)
KEEP_FUNCTION(FUN_4babe0)
KEEP_FUNCTION(FUN_4ef880)
KEEP_FUNCTION(FUN_4f0650)
KEEP_FUNCTION(FUN_505390)
KEEP_FUNCTION(FUN_520990)
KEEP_FUNCTION(FUN_411210)
KEEP_FUNCTION(FUN_4231d0)
KEEP_FUNCTION(FUN_440cc0)
KEEP_METHOD(void, Obj_440de0, FUN_440de0, (int))
KEEP_METHOD(void, Obj_440de0, FUN_446430, (int))
KEEP_METHOD(void, Obj_440de0, FUN_468870, (int))
KEEP_METHOD(void, Obj_440de0, FUN_48ee70, (int))
KEEP_METHOD(void, Obj_440de0, FUN_48eed0, (int))
KEEP_METHOD(void, Obj_440de0, FUN_48ef30, (int))
KEEP_METHOD(void, Obj_440de0, FUN_48ef40, (int))
KEEP_FUNCTION(FUN_451880)
KEEP_FUNCTION(FUN_457a20)
KEEP_FUNCTION(FUN_477310)
KEEP_FUNCTION(FUN_4866c0)
KEEP_METHOD(void, Obj_494260, FUN_494260, ())
KEEP_FUNCTION(FUN_499ba0)

void FUN_4bf3f0(int)
{
    FUN_40ec60(0);
}

struct Obj_4edda0
{
    char pad[0x88];
    int a88;
    char pad2[0x9c - 0x8c];
    int a9c;

    void FUN_4edda0(int v);
    void FUN_4f1e60(int v);
};

void Obj_4edda0::FUN_4edda0(int v)
{
    a88 = v;
}

void Obj_4edda0::FUN_4f1e60(int v)
{
    a9c = v;
}

extern int g_84bcf4;
extern int g_84bcf8;

void FUN_4ef420()
{
    g_84bcf4 = 0;
    g_84bcf8 = 0;
}

struct IntFloat
{
    int i;
    float f;
};
extern IntFloat g_5e08e8[];
extern IntFloat g_5e61d0[];

int FUN_4f6570(signed char i);

int placeholder_4f6570(signed char i)
{
    return g_5e08e8[i].i;
}

int FUN_513730(signed char i)
{
    return g_5e61d0[i].i;
}

struct Obj_7a01d0
{
    char pad[0x14];
    int a14;
    int pad18;
    int a1c;
    int pad20;
    int a24;
};
extern Obj_7a01d0 *g_7a01d0_main;

void FUN_440b90(int v)
{
    g_7a01d0_main->a14 = v;
}

void FUN_440ba0(int v)
{
    g_7a01d0_main->a1c = v;
}

extern int g_7cc1d8;
extern char g_7de784;
extern int g_810124;
extern int g_8421c0;

int FUN_448980()
{
    return g_7cc1d8 == 0;
}

int FUN_456d50();

int placeholder_456d50()
{
    return g_7de784 != 0;
}

int FUN_47ee60()
{
    return g_810124 != 0;
}

int FUN_4b00d0()
{
    return g_8421c0 != 0;
}

struct Entry_7de418
{
    char pad0[0xd];
    char b0d;
    char pad0e[0x12];
    float f20;
    float f24;
    char pad28[0x18];
    int i40;
    char pad44[0x1c];
    int i60;
    char b64;
    char pad65[7];
};
extern Entry_7de418 g_7de418_entries[];

int FUN_456d90(int i)
{
    return g_7de418_entries[i].i40;
}

int FUN_456e00(int i)
{
    return g_7de418_entries[i].i60;
}

char FUN_456e20(int i)
{
    return g_7de418_entries[i].b64;
}

char FUN_4579e0(int i)
{
    return g_7de418_entries[i].b0d;
}

extern int *g_7f8d74;

struct Obj_48cac0
{
    char pad[0x38];
    short value;

    void FUN_48cac0(int v);
    void placeholder_48cac0(int v);
};

void Obj_48cac0::placeholder_48cac0(int v)
{
    value = (short)(v + 0x50);
}

struct Obj_48cbb0
{
    char pad[0x12a4];
    char value;

    int FUN_48cbb0();
};

int Obj_48cbb0::FUN_48cbb0()
{
    return value == 0;
}

struct Obj_48e250
{
    char pad[0x18];
    float a18;
    float a1c;
    float a20;

    void FUN_48e250(float v);
    void FUN_4ed880(float v);
    void placeholder_4ed880(float v);
    void FUN_4ed890(float v);
    void placeholder_4ed890(float v);
};

void Obj_48e250::FUN_48e250(float v)
{
    a20 = v;
}

void Obj_48e250::placeholder_4ed880(float v)
{
    a1c = v;
}

void Obj_48e250::placeholder_4ed890(float v)
{
    a18 = v;
}

struct ShortPair
{
    short a;
    unsigned short b;
};
extern ShortPair g_841b4c[];
extern int g_680bd0;

int FUN_4a2120()
{
    return g_841b4c[g_680bd0].b;
}

int FUN_4f0660();
void FUN_4a9bd0(int);
void FUN_4aba80(int);

void FUN_4a9c70(int)
{
    FUN_4a9bd0(FUN_4f0660());
}

void FUN_4abcd0(int)
{
    FUN_4aba80(FUN_4f0660());
}

extern int g_8447dc[];

int FUN_4b99d0(const int *p)
{
    return g_8447dc[*p];
}

struct Inner_48dc10
{
    void FUN_48dc10(int);
};

struct Obj_4c6660
{
    char pad[0x1d80];
    Inner_48dc10 inner;

    void FUN_4c6660();
};

void Obj_4c6660::FUN_4c6660()
{
    inner.FUN_48dc10(1);
}

KEEP_FUNCTION(FUN_4bf3f0)
KEEP_METHOD(void, Obj_4edda0, FUN_4edda0, (int))
KEEP_METHOD(void, Obj_4edda0, FUN_4f1e60, (int))
KEEP_FUNCTION(FUN_4f6570)
KEEP_FUNCTION(FUN_513730)
KEEP_FUNCTION(FUN_440b90)
KEEP_FUNCTION(FUN_440ba0)
KEEP_FUNCTION(FUN_456d90)
KEEP_FUNCTION(FUN_456e00)
KEEP_FUNCTION(FUN_456e20)
KEEP_FUNCTION(FUN_4579e0)
KEEP_METHOD(void, Obj_48cac0, placeholder_48cac0, (int))
KEEP_METHOD(int, Obj_48cbb0, FUN_48cbb0, ())
KEEP_METHOD(void, Obj_48e250, FUN_48e250, (float))
KEEP_METHOD(void, Obj_48e250, placeholder_4ed880, (float))
KEEP_METHOD(void, Obj_48e250, placeholder_4ed890, (float))
KEEP_FUNCTION(FUN_4a9c70)
KEEP_FUNCTION(FUN_4abcd0)
KEEP_FUNCTION(FUN_4b99d0)
KEEP_METHOD(void, Obj_4c6660, FUN_4c6660, ())

struct Entry_899b98
{
    char pad[0x78];
    int a;
    int b;
    int c;
    char rest[0xa0 - 0x84];
};
extern Entry_899b98 g_899b98[];

void FUN_4083c0(int i, int a, int b, int c)
{
    Entry_899b98 *e = &g_899b98[i];
    e->a = a;
    e->b = b;
    e->c = c;
}

extern int g_74fe7c;
void FUN_41b5c0();
void FUN_486450();
void FUN_41b7a0();
void FUN_418490();

void FUN_41bd10()
{
    if (g_74fe7c)
    {
        FUN_41b5c0();
        FUN_486450();
        FUN_41b7a0();
        FUN_41b5c0();
        FUN_418490();
        FUN_41b7a0();
    }
}

struct Obj_436240
{
    char pad[0x14];
    int a14;
    int a18;
    int pad1c[2];
    int a24;
    int a28;
    int a2c;

    bool FUN_436240();
};

bool Obj_436240::FUN_436240()
{
    if (a18 == 0 && a24 == 0 && a2c == 0 && a28 == 0 && a14 == 9)
        return true;
    return false;
}

struct Mask16
{
    unsigned int mask;
    int pad[3];
};
extern Mask16 g_7d6770[];
extern Mask16 g_7d6780_fallback;
int FUN_47f110();

unsigned int FUN_4536c0(unsigned int bits)
{
    Mask16 *m;
    int i = FUN_47f110();
    if (i >= 0)
        m = &g_7d6770[i];
    else
        m = &g_7d6780_fallback;
    return m->mask & bits;
}

struct D3DXMATRIX;
void FUN_409f90(const D3DXMATRIX *);
struct D3DXVECTOR3;
void FUN_40a7d0(D3DXVECTOR3 *, const D3DXVECTOR3 *);
void FUN_40a010();
void *FUN_44bea0();
void *FUN_44bec0();

void FUN_456290(int select, D3DXVECTOR3 *value)
{
    if (select == 0)
        FUN_409f90((const D3DXMATRIX *)FUN_44bea0());
    else
        FUN_409f90((const D3DXMATRIX *)FUN_44bec0());
    FUN_40a7d0(value, value);
    FUN_40a010();
}

extern char g_7d68c9;
extern char g_7d68ca;

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Obj_4942b0
{
    int pad;
    Inner_48f8e0 inner;
    int pad2;
    int a14;
    int pad18[3];
    int a24;

    void FUN_4942b0();
    char FUN_494410();
    char FUN_4946e0();
};

void Obj_4942b0::FUN_4942b0()
{
    a14 = 6;
    g_7d68c9 = 1;
    g_7d68ca = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
}

int FUN_401030(int);
void FUN_49ad00();
void FUN_428600();
void FUN_487240();
void FUN_44fcc0(int);
void FUN_44fce0(int);

void FUN_49b140()
{
    FUN_401030(0);
    FUN_49ad00();
    FUN_428600();
    FUN_487240();
    FUN_44fcc0(0);
    FUN_44fce0(0);
}

struct Global_83039c
{
    void FUN_48bfe0();
};
extern Global_83039c g_83039c;

void FUN_43f8c0(int);

void FUN_49e3e0()
{
    g_83039c.FUN_48bfe0();
    FUN_4035f0();
    int r = FUN_4035f0()->FUN_440dc0();
    if (r != -1)
        FUN_43f8c0(r);
}

KEEP_FUNCTION(FUN_4083c0)
KEEP_METHOD(bool, Obj_436240, FUN_436240, ())
KEEP_FUNCTION(FUN_4536c0)
KEEP_METHOD(void, Obj_4942b0, FUN_4942b0, ())

extern int g_7d3a7c;
extern char g_6870cc[];

void FUN_4b5af0(char *text, int pos)
{
    if (g_7d3a7c)
    {
        text[pos] = g_6870cc[(g_7d3a7c - 1) % 3];
        text[pos + 1] = 'A';
        text[pos + 2] = 'L';
    }
}

void FUN_49fa60();
void FUN_4406a0(int, char);
void FUN_440110(int, int);
extern int g_8449f0;
extern char g_844941;

void FUN_4bf340(char mode, int slot)
{
    FUN_49fa60();
    FUN_4406a0(slot, mode);
    FUN_440110(0x181, 0xd);
    g_8449f0 = slot;
    g_844941 = mode;
}

struct Obj_4c0060
{
    char pad[8];
    unsigned char b8;
    char pad9;
    unsigned char ba;
    char padb[5];
    short w10;
    short w12;
};
#define CLEAR_B8(o) (o)->b8 &= ~3
#define CLEAR_BA(o) (o)->ba &= ~3
extern int g_844950;

// NONMATCHING: the EXE clears 0xa through a register, 0x8 in memory.
void FUN_4c0060(Obj_4c0060 *o)
{
    CLEAR_B8(o);
    CLEAR_BA(o);
    g_844950 = 0;
    o->w10 = 0x708;
    o->w12 = 0x3c;
}

// NONMATCHING: same as FUN_4c0060.
void FUN_4c02b0(Obj_4c0060 *o)
{
    CLEAR_B8(o);
    CLEAR_BA(o);
    g_844950 = 0;
    o->w10 = 0x258;
    o->w12 = 0x3c;
}

struct Inner_4eda60
{
    void FUN_4eda60();
};

struct Obj_4c6610
{
    char pad[0xa94];
    VirtualInner panel;
    char pad2[0x1d44 - 0xa98];
    Inner_4eda60 inner;
    char pad3[0x21f8 - 0x1d45];
    int a21f8;

    void FUN_4c6610();
};

void Obj_4c6610::FUN_4c6610()
{
    a21f8 = 1;
    inner.FUN_4eda60();
    panel.v4();
}

struct Obj_4e1230
{
    char pad[0x38];
    int a38;
    char pad2[0x258 - 0x3c];
    Obj_465250 a;
    char pad3[0x2f8 - 0x259];
    Obj_465250 b;

    void FUN_4e1230();
    void FUN_4e0d80();
};

void Obj_4e1230::FUN_4e1230()
{
    a.FUN_465250();
    b.FUN_465250();
    a38 = 5;
    FUN_4e0d80();
}

KEEP_FUNCTION(FUN_4c0060)
KEEP_FUNCTION(FUN_4c02b0)
KEEP_METHOD(void, Obj_4c6610, FUN_4c6610, ())
KEEP_METHOD(void, Obj_4e1230, FUN_4e1230, ())

struct Obj_44b8d0
{
    char pad[0x5c];
    int a5c;
    int pad60;
    short w64;
};
extern int g_7d3064;
struct Table_780140
{
    int pad[3];
    int count;
};
extern Table_780140 *g_780140[];
extern short *g_780228[];
short FUN_43d470(int i);

short FUN_44b8d0(Obj_44b8d0 *o)
{
    if (o->a5c)
    {
        short r = g_7d3064 ? 0 : FUN_43d470(0);
        return r;
    }
    return o->w64;
}

extern int g_78024c;
int FUN_47ef30(int);
int FUN_4b1dd0();

int FUN_4524b0()
{
    int result = 0;
    if (FUN_47ef30(g_78024c) || FUN_4b1dd0())
        result = 1;
    return result;
}

extern int g_680ad4;
extern unsigned char g_79fb48[];

int FUN_476350()
{
    int i;
    int result = 0x19a;
    for (i = 9; i < g_680ad4 + 8; i++)
    {
        if (!(g_79fb48[i] & 3))
        {
            result = i;
            break;
        }
    }
    return result;
}

struct Obj_82f5f0
{
    unsigned int FUN_4f1e70();
    D3DXMATRIX *FUN_4f1ec0(int);
    void FUN_4f2320(int, int, float);
    void FUN_4f1e60(int);
    char bytes[0xa4];
};
extern Obj_82f5f0 g_82f5f0[];

void FUN_487bb0(const int *index, int a, int b)
{
    Obj_82f5f0 *o = &g_82f5f0[*index];
    o->FUN_4f2320(a, 0, 0);
    o->FUN_4f1e60(b);
}

void FUN_43f900(int);
void FUN_424ae0();
int FUN_42e020(int, int, int);
void FUN_401000(int, int, int);

void FUN_49a450()
{
    FUN_43f900(0x258);
    FUN_424ae0();
    FUN_42e020(0, 0, 0x78);
    FUN_401000(1, 0x1c, 0);
}

struct Obj_4db420
{
    char pad[0x3d];
    char a3d;
    char pad2[0x26ee8 - 0x3e];
    Obj_51bc30 a;
    char pad3[0x27000 - 0x26ee8 - sizeof(Obj_51bc30)];
    Obj_465250 c;
    char pad4[0x270a0 - 0x27001];
    Obj_465250 b;

    void FUN_4db420();
};

void Obj_4db420::FUN_4db420()
{
    a.FUN_51bc30();
    a3d = 0;
    b.FUN_465250();
    c.FUN_465250();
}

struct Inner_48dda0
{
    void FUN_48dda0();
    void FUN_48dc60(int);
};

struct Inner_4ed3e0
{
    void FUN_4ed3e0();
};

struct Obj_4e1860
{
    char pad[0xb004];
    Inner_4ed3e0 c;
    char pad2[0xb040 - 0xb005];
    VirtualInner a;
    char pad3[0xc2f0 - 0xb044];
    Inner_48dda0 b;

    void FUN_4e1860();
};

void Obj_4e1860::FUN_4e1860()
{
    a.v3();
    b.FUN_48dda0();
    c.FUN_4ed3e0();
}

struct Vec3_8577d8
{
    float x, y, z;
};

struct Entry_8577d8
{
    void FUN_513a30(int);
    void FUN_513ba0(int);
    void FUN_514910(const int *);
    void FUN_514ac0(const int *);
    void FUN_514c30(const int *);

    int pad0;
    int a4;
    int a8;
    int padc;
    int a10;
    int a14;
    char pad18[0x20];
    Vec3_8577d8 a38;
    Vec3_8577d8 a44;
    char pad50[8];
    int a58;
    int a5c;
};
extern Entry_8577d8 g_8577d8[];

void FUN_514800(const int *index, int value, int second)
{
    Entry_8577d8 *e = &g_8577d8[*index];
    if (second == 0)
        e->a58 = value;
    else
        e->a5c = value;
}

struct Global_77ff90
{
    void FUN_434eb0();
};
extern Global_77ff90 g_77ff90;
extern char g_65a7a4[];
extern char g_98a650[];
extern char *g_7d68ac_session;

struct Obj_491860
{
    void FUN_491860(void *, int);
};

bool FUN_5153e0(Obj_491860 *o)
{
    if (g_7d68ac_session == g_98a650)
    {
        o->FUN_491860(&g_77ff90, 0x14);
        g_77ff90.FUN_434eb0();
    }
    return true;
}

bool FUN_515410(Obj_491860 *o)
{
    o->FUN_491860(g_65a7a4, 0x28);
    if (g_7d68ac_session == g_98a650)
        g_77ff90.FUN_434eb0();
    return true;
}

void FUN_42d280(int, int, int, int, float, int);

struct Obj_51bfd0
{
    float x;
    float y;
    char pad[0x20];
    int a28;
    int a2c;
    int a30;

    void FUN_51bfd0();
};

void Obj_51bfd0::FUN_51bfd0()
{
    FUN_42d280(a28, (int)x, (int)y, 0, (float)a30, a2c);
}

KEEP_FUNCTION(FUN_44b8d0)
KEEP_FUNCTION(FUN_514800)
KEEP_FUNCTION(FUN_5153e0)
KEEP_FUNCTION(FUN_515410)
KEEP_METHOD(void, Obj_4db420, FUN_4db420, ())
KEEP_METHOD(void, Obj_4e1860, FUN_4e1860, ())
KEEP_METHOD(void, Obj_51bfd0, FUN_51bfd0, ())

struct Entry_5212a0
{
    char pad[8];
    short w8;
    signed char ba;
    char bb;
    char rest[0x14 - 0xc];
};

void FUN_5212a0(Entry_5212a0 *entries, char value)
{
    for (int i = 0; i < 100; i++)
    {
        if (entries[i].w8 < 0 || entries[i].ba < 0)
            return;
        entries[i].bb = value;
    }
}

struct D3DXMATRIX
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixPerspectiveOffCenterRH(D3DXMATRIX *, float, float, float, float, float, float);
extern D3DXMATRIX *g_89b564;

struct Obj_525f80
{
    void FUN_525f80();
};
extern int g_659930;

struct Obj_432d20
{
    char pad[0x14];
    Obj_525f80 *a14;
    int a18;
    int pad1c;
    int a20;

    void FUN_432d20();
    void FUN_48f900();
};

void Obj_432d20::FUN_432d20()
{
    if (a14)
    {
        a14->FUN_525f80();
        a14 = 0;
    }
    g_659930 = 0;
    a18 = 0;
    a20 = 0;
    FUN_48f900();
}

void FUN_4249f0(int);

struct Obj_4469f0
{
    char pad[0xac];
    int count;
    int limit;

    void FUN_4469f0();
    void FUN_446440();
};

void Obj_4469f0::FUN_4469f0()
{
    if (count < limit)
    {
        count++;
        FUN_4249f0(1);
    }
    FUN_446440();
}

extern int g_7d26b8[];
extern int g_7d26c4[];
void FUN_440cd0(int *);
void FUN_44a080();

void FUN_44a1a0()
{
    for (int i = 0; i < 3; i++)
    {
        if (g_7d26c4[i])
            FUN_440cd0(&g_7d26b8[i]);
    }
    FUN_44a080();
}

void FUN_44ba50(int v)
{
    if (v == 0)
        FUN_4249f0(0x884);
    else if (v == 0x190)
        FUN_4249f0(0x8084);
}

int FUN_43f960();

int FUN_450750(int v)
{
    int result = 0;
    if (FUN_43f960())
    {
        if (v == 14)
            result = 1;
    }
    else if (v == 4)
        result = 1;
    return result;
}

unsigned int FUN_4536f0(unsigned int bits)
{
    Mask16 *m;
    int i = FUN_47f110();
    if (i >= 0)
        m = &g_7d6770[i];
    else
        m = &g_7d6780_fallback;
    return m->pad[1] & bits;
}

struct Obj_79f010
{
    char pad[0x68];
    int a68;
    char pad2[0xc];
    int a78;
};

struct Entry_79f010
{
    Obj_79f010 *obj;
    char rest[0x38];
};
extern Entry_79f010 g_79f010[];
int FUN_46c530();

struct Obj_48d620
{
    char pad[0x38];
    Inner_48dda0 a;
    char pad2[0x4d4 - 0x39];
    VirtualInner b;
    char pad3[0x960 - 0x4d8];
    VirtualInner c;

    void FUN_48d620();
};

void Obj_48d620::FUN_48d620()
{
    c.v3();
    a.FUN_48dda0();
    b.v3();
}

struct Reader_491860
{
    char *data;
    int pad[2];
    int pos;

    char FUN_491840(int offset, int count);
    void FUN_491860(char *dst, int count);
    int FUN_48ffd0();
    char FUN_430780();
};

void Reader_491860::FUN_491860(char *dst, int count)
{
    char *d = dst;
    while (count--)
        *d++ = data[pos++];
}

extern int g_780258;
unsigned char FUN_45a2b0(int);

struct Obj_496410
{
    char pad[0x10];
    unsigned char b10;
    char pad2[0xc36 - 0x11];
    unsigned char bc36;
};

int FUN_496410(Obj_496410 *o)
{
    if (g_780258 == 4)
        return FUN_45a2b0(o->b10);
    return o->bc36;
}

KEEP_FUNCTION(FUN_5212a0)
KEEP_METHOD(void, Obj_432d20, FUN_432d20, ())
KEEP_METHOD(void, Obj_4469f0, FUN_4469f0, ())
KEEP_FUNCTION(FUN_44ba50)
KEEP_FUNCTION(FUN_450750)
KEEP_FUNCTION(FUN_4536f0)
KEEP_METHOD(void, Obj_48d620, FUN_48d620, ())
KEEP_METHOD(void, Reader_491860, FUN_491860, (char *, int))
KEEP_FUNCTION(FUN_496410)

struct Global_988e90
{
    int state;
    int pad[3];
    int a10;
    char a14;

    void FUN_48f8e0();
};
extern Global_988e90 g_988e90;

void FUN_4306a0()
{
    g_988e90.a14 = 0;
    g_659930 = 0;
    g_988e90.a10 = 0x3c;
    g_988e90.FUN_48f8e0();
    g_988e90.state = 1;
}



extern int g_780180[];
void FUN_43db00(int);

void FUN_43de50(int i)
{
    if (g_780140[i])
        FUN_440cd0(&g_780180[i]);
    FUN_43db00(i);
}

struct Inner_4659f0
{
    void FUN_4659f0();
    int FUN_4652e0();
    int pad[2];
    int value;
};

struct Obj_4469c0
{
    int pad;
    Inner_4659f0 inner;

    void FUN_4469c0();
    void FUN_446440();
};

void Obj_4469c0::FUN_4469c0()
{
    inner.FUN_4659f0();
    if (inner.FUN_4652e0() || inner.value == -1)
        FUN_446440();
}

struct Pair_5a46a4
{
    int a;
    int b;
};
extern Pair_5a46a4 g_5a46a4[][2];
extern int g_638e9c;
extern unsigned char g_7d3a88;
int FUN_448cd0(int);

int FUN_452340()
{
    int r = FUN_448cd0(g_5a46a4[g_638e9c][g_7d3a88].a);
    if (r == -1)
        r = 2;
    return r;
}

char *FUN_4661c0(char *p, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (*p & 1)
        {
            if (i)
                p += 0x10;
            else
                p += 0x1c;
        }
        else
        {
            if (i)
                p += 8;
            else
                p += 0x14;
        }
    }
    return p;
}

struct CharPair
{
    signed char a;
    signed char b;
};
extern CharPair g_5b3c34[];

int FUN_46c840(signed char key)
{
    for (int i = 0;; i++)
    {
        if (g_5b3c34[i].a >= 0 && g_5b3c34[i].a == key)
            return g_5b3c34[i].b;
    }
}

int FUN_46c870(signed char key)
{
    for (int i = 0;; i++)
    {
        if (g_5b3c34[i].b >= 0 && g_5b3c34[i].b == key)
            return g_5b3c34[i].a;
    }
}

void FUN_40a240();
void FUN_40a0d0(void *);

void FUN_483cb0(char *o)
{
    FUN_409f90((const D3DXMATRIX *)(o + 0x140));
    FUN_40a240();
    FUN_40a0d0(o + 0x1c0);
    FUN_40a010();
}

void FUN_4f1860();
extern char g_830394;
extern int g_83038c;
extern int g_830384;
extern int g_830388;
extern char g_8361b4;
extern int g_83616c;
extern int g_836164;
extern int g_836168;

void FUN_48b920()
{
    g_830394 = 0;
    FUN_4f1860();
    g_83038c = 1;
    g_830384 = 0;
    g_830388 = 0;
}

void FUN_4957a0()
{
    g_8361b4 = 0;
    FUN_4f1860();
    g_83616c = 1;
    g_836164 = 0;
    g_836168 = 0;
}

void FUN_440b20();
void FUN_4b7630();
void FUN_4b72f0(int);

void FUN_4af1d0(int)
{
    FUN_401030(1);
    FUN_49a650();
    FUN_428600();
    FUN_440b20();
    FUN_4b7630();
    FUN_4b72f0(1);
}

KEEP_FUNCTION(FUN_43de50)
KEEP_METHOD(void, Obj_4469c0, FUN_4469c0, ())
KEEP_FUNCTION(FUN_46c840)
KEEP_FUNCTION(FUN_46c870)
KEEP_FUNCTION(FUN_483cb0)
KEEP_FUNCTION(FUN_4af1d0)

struct Entry_85b368
{
    int type;
    char rest[0x28];
};
extern int g_85b350;
extern Entry_85b368 g_85b368[];

struct Counter_511d50
{
    int pad[3];
    int count;

    void FUN_511d50();
    void FUN_512390();
};

void Counter_511d50::FUN_511d50()
{
    count = 0;
    for (int i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].type == 4)
            count++;
    }
}

void Counter_511d50::FUN_512390()
{
    count = 0;
    for (int i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].type == 1)
            count++;
    }
}

void FUN_408880();
void FUN_401b80(void *, void *, int, int);
extern char g_860040[];
extern char g_85ff20[];

void FUN_402170()
{
    FUN_408880();
    FUN_401b80(g_860040, g_85ff20, 5, 7);
    g_89ede0 = 0;
    g_89ede8 = 0;
    FUN_408880();
}

struct __declspec(align(16)) Matrix16
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationX(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationY(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);

KEEP_METHOD(void, Counter_511d50, FUN_511d50, ())
KEEP_METHOD(void, Counter_511d50, FUN_512390, ())

typedef unsigned long DWORD;
extern "C" __declspec(dllimport) DWORD __stdcall SetFilePointer(void *, long, long *, DWORD);
extern "C" __declspec(dllimport) int __stdcall WriteFile(void *, const void *, DWORD, DWORD *, void *);

struct FileHandle
{
    void *handle;
    int pad;
    long offset;
};

DWORD FUN_424370(const void *data, DWORD size, FileHandle *file)
{
    DWORD written;
    if (file)
    {
        written = 0;
        SetFilePointer(file->handle, file->offset, 0, 0);
        WriteFile(file->handle, data, size, &written, 0);
        return written;
    }
    return 0;
}

struct Inner_446fc0
{
    void FUN_446fc0();
    void FUN_4464f0();
};

struct Entry20_446fc0
{
    int a[4];
    int b[4];
};

struct Voice_446fc0
{
    Obj_465250 sound;
    char pad1[0x9f];
};

struct Stack_446fc0
{
    char b0;
    char b1[4];
    char pad5[3];
    Entry20_446fc0 items[32];
    int count;
    Voice_446fc0 voices[4];

    void FUN_446fc0();
    void FUN_446d90(int, int, int, int, int, int, int, int);
    void FUN_447090();
};

// NONMATCHING: the EXE keeps inc/dec around the index and adds the base once.
void Stack_446fc0::FUN_446fc0()
{
    if (count < 31)
    {
        count++;
        Entry20_446fc0 *e = &items[count - 1];
        FUN_446d90(e->a[0], e->b[0], e->a[1], e->b[1], e->a[2], e->b[2], e->a[3], e->b[3]);
    }
}

struct Obj_440e10
{
    char pad[0x220];
    signed char top;
    char a[0x20];
    char b[0x20];
    char pad2[0x51c - 0x261];
    Inner_446fc0 inner;

    void FUN_440e10();
    void FUN_440e60();
};

void Obj_440e10::FUN_440e10()
{
    if (top < 0x20)
    {
        top++;
        a[top] = a[top - 1];
        b[top] = b[top - 1];
        inner.FUN_446fc0();
    }
}

void FUN_44bae0(int t)
{
    if (t < 0x110)
    {
        if (t % 80 == 0)
            FUN_4249f0(0x8b);
        if (t % 140 == 0)
            FUN_4249f0(0x8a);
    }
}

void FUN_44bbf0(int t)
{
    if (t < 0x12c)
    {
        if (t % 100 == 0)
            FUN_4249f0(0x8b);
        if (t % 160 == 0)
            FUN_4249f0(0x91);
    }
}

void FUN_44bc60(int t)
{
    if (t < 0x154)
    {
        if (t % 100 == 0)
            FUN_4249f0(0x88);
        if (t % 160 == 0)
            FUN_4249f0(0x87);
    }
}

KEEP_FUNCTION(FUN_424370)
KEEP_METHOD(void, Obj_440e10, FUN_440e10, ())
KEEP_FUNCTION(FUN_44bae0)
KEEP_FUNCTION(FUN_44bbf0)
KEEP_FUNCTION(FUN_44bc60)

struct Obj_466460
{
    int pad;
    int last;
    int rows[15][4];
};

void FUN_466460(Obj_466460 *o)
{
    if (o->last == 0)
    {
        int last = 0;
        for (int r = 0; r < 15; r++)
        {
            for (int i = 0; i < 4; i++)
            {
                if (o->rows[r][i] == -1)
                {
                    o->last = last;
                    break;
                }
                last = o->rows[r][i];
            }
        }
    }
}

struct Obj_7f9228
{
    char pad[0x11d];
    unsigned char b11d;
};
extern Obj_7f9228 *g_7f9228;
extern unsigned char g_64bfed;
extern int g_7f8d80;
void FUN_466be0(int *, char, int);
void FUN_466be0(int *, unsigned char, int);
void FUN_466be0(int *, unsigned char, char);
int FUN_416700(int, int, int, int, int, int, unsigned char);

void FUN_467760(char value)
{
    int buffer[64];
    FUN_466be0(buffer, g_7f9228->b11d, value);
    g_7f8d80 = FUN_416700(0, 0, 0, 0, 0, 0, g_64bfed);
}

int FUN_456d40();
int FUN_456d70();
int FUN_43f980();
void FUN_43f990(int);
void FUN_457940();

void FUN_49a400()
{
    if (FUN_456d40() + 0x294 < 0 && FUN_456d70())
    {
        FUN_428600();
        FUN_43f8c0(0x22);
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
    if (g_780258 == 4)
        FUN_457940();
}

struct Obj_437930
{
    int pad;
    Inner_48f8e0 inner;
    int pad10[2];
    int a18;
    int a1c;
    int pad20[2];
    Obj_525f80 *a28;
    int pad2c[2];
    int a34;
    int a38;
};
extern int g_65f0f0;
extern int g_65f0f4;

void FUN_437930(Obj_437930 *o)
{
    o->a34 = 2;
    if (o->a28)
    {
        o->a28->FUN_525f80();
        o->a28 = 0;
    }
    o->a18 = g_65f0f0;
    o->a1c = g_65f0f4;
    o->a38 = 0;
    o->inner.FUN_48f8e0();
    o->inner.value = 1;
}

KEEP_FUNCTION(FUN_466460)

struct PairEntry
{
    char pad[0x30];
    int priority;
    unsigned int mask;
    unsigned int shift;
    char rest[0x6c - 0x3c];
};
extern unsigned char g_7dd138;

struct PairTable
{
    PairEntry entries[8];

    void FUN_456820(unsigned int mask, int priority);
};

// NONMATCHING: register allocation (same loop as FUN_4567d0).
void PairTable::FUN_456820(unsigned int mask, int priority)
{
    unsigned int m = mask;
    unsigned int n;
    for (n = 0; n < 14; n++)
    {
        if ((m & 3) == 2)
            break;
        m >>= 2;
    }
    PairEntry *e = &entries[g_7dd138];
    if (n > e->shift)
    {
        e->shift = n;
        e->mask = mask;
        e->priority = priority;
    }
}

struct IntVec3
{
    int x, y, z;
};
extern short g_7f8a78;
extern short g_7f8a7a;
extern char g_7f8a7c;
extern int g_7f8a80;
extern IntVec3 g_7f8a84;
extern float g_7f8b44;

// NONMATCHING: store scheduling.
void FUN_45ca20(short a, short b, int c)
{
    g_7f8a78 = a;
    g_7f8a7a = b;
    g_7f8a80 = c;
    g_7f8a7c = 0;
    g_7f8a84 = *(IntVec3 *)(g_799d18 + 0x14);
    g_7f8b44 = 0.0f;
}

KEEP_METHOD(void, PairTable, FUN_456820, (unsigned int, int))

struct Inner_48dc60
{
    void FUN_48dc60(int);
    void FUN_48dc10(int);
};

struct Obj_4ede00
{
    char pad[0x574];
    Inner_48dc60 inner;

    void FUN_4ede00();
    void FUN_4ede10();
};

void Obj_4ede00::FUN_4ede00()
{
    inner.FUN_48dc60(1);
}

void Obj_4ede00::FUN_4ede10()
{
    inner.FUN_48dc10(1);
}

struct Obj_50faf0
{
    char pad[0x1e];
    char a1e;

    void FUN_50faf0();
};

void Obj_50faf0::FUN_50faf0()
{
    FUN_49a650();
    a1e = 0;
}

struct Block3c
{
    char bytes[0x3c];
};
extern Block3c g_5e8a88[];

Block3c *FUN_520950(signed char i)
{
    return &g_5e8a88[i];
}


unsigned int FUN_440370(int i)
{
    return g_79fb48[i] & 4;
}

unsigned int FUN_440a50(int i)
{
    return g_79fb48[i] & 0x10;
}

struct Block48
{
    char bytes[0x48];
};
extern Block48 g_7c2800[];
Block48 *FUN_448810(int i);

extern int g_7d2e88;
extern int g_7f1960;
extern int g_656234;
extern int g_836174;
extern int g_67f614;

int FUN_44be30()
{
    return g_7d2e80 > 0x11;
}

int FUN_44be40()
{
    return g_7d2e88 != 0x14;
}

int FUN_45aee0()
{
    return g_7f1960 == 2;
}

bool FUN_48b350()
{
    return g_656234 < 0x3c;
}

int FUN_4954a0()
{
    return g_836174 < 0x3c;
}

int FUN_495b00()
{
    return g_780258 == 4;
}

int FUN_4999c0()
{
    return g_67f614 != -1;
}

int FUN_4b00e0()
{
    return g_8421c0 == 5;
}

void FUN_44e590();
void FUN_44cf00();
void FUN_44f190();

void FUN_44f7c0()
{
    FUN_44e590();
    FUN_44cf00();
    FUN_44f190();
}

struct Obj_470560
{
    char pad[0x10d0];
    int value;
};

void FUN_470560(Obj_470560 *o)
{
    o->value = -1;
}

extern int g_830be8;

struct Obj_490020
{
    char pad[0x14];
    char a14;

    void FUN_490020();
    void FUN_48f900();
};

void Obj_490020::FUN_490020()
{
    a14 = 0;
    g_830be8 = 0;
    FUN_48f900();
}

void FUN_44c020();
struct Obj_4695c0;
void FUN_4695c0(Obj_4695c0 *);
void FUN_4b7030();
void FUN_4b8c00();
extern unsigned char g_79fb50;
extern int g_842840;
extern int g_84a210;

void FUN_499d80()
{
    if (g_780258 == 4)
        FUN_44c020();
}

void FUN_49f400(Obj_4695c0 *o)
{
    if (g_79fb50 & 3)
        FUN_4695c0(o);
}

void FUN_4b7440()
{
    if (g_842840 == 0x16)
        FUN_4b7030();
}

void FUN_4bee80()
{
    if (g_84a210 == 0)
        FUN_4b8c00();
}

extern unsigned char *g_79f5ec_bytes;

unsigned int FUN_4af5a0()
{
    return (*g_79f5ec_bytes >> 2) & 1;
}

unsigned int FUN_4afb60();
unsigned int FUN_4afb90();

extern signed char g_842851;
extern CharPair g_5c6b7c[];

char FUN_4b7120()
{
    return g_5c6b7c[g_842851].b;
}

char FUN_4b7130()
{
    return g_5c6b7c[g_842851].a;
}

extern float g_68a66c;
extern float g_68a674;

KEEP_METHOD(void, Obj_4ede00, FUN_4ede00, ())
KEEP_METHOD(void, Obj_4ede00, FUN_4ede10, ())
KEEP_METHOD(void, Obj_50faf0, FUN_50faf0, ())
KEEP_FUNCTION(FUN_520950)
KEEP_FUNCTION(FUN_440370)
KEEP_FUNCTION(FUN_440a50)
KEEP_FUNCTION(FUN_470560)
KEEP_METHOD(void, Obj_490020, FUN_490020, ())

extern "C" D3DXMATRIX *__stdcall D3DXMatrixInverse(D3DXMATRIX *, float *, const D3DXMATRIX *);

struct Obj_4d8fc0
{
    char pad[0x158];
    VirtualInner inner;

    void FUN_4d8fc0();
};

void Obj_4d8fc0::FUN_4d8fc0()
{
    inner.v3();
}

char FUN_4c50c0();

void FUN_4e7970()
{
    if (FUN_4c50c0())
        FUN_4c5110();
}

int __stdcall FUN_4ebd40(int v)
{
    return v == 0x41;
}

extern float g_84bd00;

void FUN_4ef410(float v)
{
    g_84bd00 = v;
}

extern int g_84de64;

int FUN_4f21b0()
{
    return g_84de64 != 1;
}

struct Obj_4f4950
{
    void FUN_4f4950(int);
};

void FUN_4f4b80(int a, Obj_4f4950 *o)
{
    o->FUN_4f4950(a);
}

struct Block800
{
    char bytes[0x800];
};
extern Block800 g_858710[];

Block800 *FUN_514eb0(const int *p)
{
    return &g_858710[*p];
}

extern int g_89b568;

void FUN_440a30(int, int);

void FUN_424b40()
{
    FUN_440a30(0x17f, 1);
}

extern int g_7551b4;
extern char g_95b250;
extern int g_64e08c;
extern int g_819634;

int FUN_4297f0(int v)
{
    int old = g_7551b4;
    g_7551b4 = v;
    return old;
}

char FUN_42f320(char v)
{
    char old = g_95b250;
    g_95b250 = v;
    return old;
}

int FUN_46e4a0(int v)
{
    int old = g_64e08c;
    g_64e08c = v;
    return old;
}

int FUN_482e70(int v)
{
    int old = g_819634;
    g_819634 = v;
    return old;
}

void FUN_440b20()
{
    FUN_440cd0(&g_7a01d0_main->a24);
}

struct Global_7cc1e0
{
    int FUN_448b10(int);
};
extern Global_7cc1e0 g_7cc1e0;

int FUN_448cd0(int v)
{
    return g_7cc1e0.FUN_448b10(v);
}

struct Obj_6a54e0
{
    int id;
    char pad4[0x7a];
    short w7e;
};
extern Obj_6a54e0 *g_6a54e0[];

short FUN_44c990(int i)
{
    return g_6a54e0[i]->w7e;
}

struct Entry_5a4744
{
    int a;
    int b[3];
    float f;
    int pad;
};
extern Entry_5a4744 g_5a4744[];

int FUN_452390()
{
    return g_5a4744[g_638e9c].a;
}

int *FUN_4523a0()
{
    return g_5a4744[g_638e9c].b;
}

void FUN_46c2b0(int v)
{
    g_7f9460.FUN_481640(v);
}

void FUN_46c2c0(int v)
{
    g_7f9460.FUN_482af0(v);
}

void FUN_46c380(int v)
{
    g_7f9460.FUN_481650(v);
}

void FUN_40a190(void *);

void FUN_487740(char *p)
{
    FUN_40a190(p + 0x70);
}

struct Obj_48f900
{
    int pad;
    int a4;
    int a8;
    int ac;

    void FUN_48f900();
};

struct Obj_83637c
{
    char pad[0x14];
    int a14;
    char pad2[8];
    int a20;
    char pad3[0x10];
    int a34;
};
extern Obj_83637c *g_83637c;

int FUN_495880()
{
    if (g_83637c)
        return g_83637c->a34;
    return 0;
}

int FUN_495b10()
{
    if (g_83637c)
        return g_83637c->a14;
    return 0;
}

extern int g_841b20[];

void FUN_49f7c0(int i, int v)
{
    g_841b20[i] = v;
}

KEEP_METHOD(void, Obj_4d8fc0, FUN_4d8fc0, ())
KEEP_FUNCTION(FUN_4ebd40)
KEEP_FUNCTION(FUN_4ef410)
KEEP_FUNCTION(FUN_4f4b80)
KEEP_FUNCTION(FUN_514eb0)
KEEP_FUNCTION(FUN_4297f0)
KEEP_FUNCTION(FUN_42f320)
KEEP_FUNCTION(FUN_46e4a0)
KEEP_FUNCTION(FUN_482e70)
KEEP_FUNCTION(FUN_448cd0)
KEEP_FUNCTION(FUN_44c990)
KEEP_FUNCTION(FUN_46c2b0)
KEEP_FUNCTION(FUN_46c2c0)
KEEP_FUNCTION(FUN_46c380)
KEEP_FUNCTION(FUN_487740)
KEEP_FUNCTION(FUN_49f7c0)

extern int g_8420fc;
extern int g_842804;

void FUN_4aeee0()
{
    FUN_428600();
    g_8420fc = 0;
}

void FUN_4b0950()
{
    FUN_428600();
    g_842804 = 0;
}

void FUN_4af550()
{
    g_79f5ec[0x20] = 0x7fffffff;
}

extern int g_84d8f0;

int FUN_4f0910(int v)
{
    int old = g_84d8f0;
    g_84d8f0 = v;
    return old;
}

struct Entry_5e0988
{
    float f;
    int pad;
    char c;
    char pad2[3];
};
extern Entry_5e0988 g_5e0988[];

char FUN_4f65a0(signed char i)
{
    return g_5e0988[i].c;
}

struct VirtualRead
{
    virtual void Read(void *, int);
};

void FUN_515ee0(VirtualRead *o)
{
    o->Read(g_65a7a4, 0x28);
}

struct Inner_423f10
{
    int pad[4];
    int a10;
};

int FUN_423f10(Inner_423f10 **p)
{
    if (p)
        return (*p)->a10;
    return 0;
}

struct Obj_440dc0
{
    char pad[0x21c];
    int value;

    int FUN_440dc0();
};

int Obj_440dc0::FUN_440dc0()
{
    int r = value;
    value = -1;
    return r;
}

struct Inner_7d3188
{
    char pad[0x3c];
    int a3c;
};

struct Obj_7d3188
{
    char pad[0x14];
    Inner_7d3188 *a14;
};
extern Obj_7d3188 *g_7d3188_obj;
void *FUN_44bdb0();

int FUN_452370()
{
    int r = -1;
    if (g_638e9c > 4)
        r = g_638e9c;
    return r;
}

struct Obj_454200
{
    char pad[5];
    char b5;
    char pad6;
    char b7;
    char b8;

    void FUN_454200();
};

void Obj_454200::FUN_454200()
{
    g_659930 = 0;
    b5 = 0;
    b7 = 0;
    b8 = 0;
}

struct Global_83612c
{
    char FUN_4946e0();
};
extern Global_83612c g_83612c;
extern char g_7d68d1;

char FUN_454240()
{
    g_7d68d1 = 1;
    return g_83612c.FUN_4946e0();
}

struct Global_7de418
{
    char FUN_456870();
};
extern Global_7de418 g_7de418_obj;

int FUN_456d70()
{
    return g_7de418_obj.FUN_456870() != 0;
}

struct Obj_80fb0c
{
    char pad[0x18];
    int a18;
    char pad1c[0x14];
    unsigned char flags;
};
extern Obj_80fb0c *g_80fb0c;

int FUN_46c810()
{
    if (g_80fb0c)
        return g_80fb0c->a18;
    return -1;
}

struct Obj_48e510
{
    int pad;
    int a4;
    int a8;
    char pad2[0x28];
    int a34;
    int a38;

    void FUN_48e510(int a, int b);
    void FUN_4edcc0(int a, int b);
};

void Obj_48e510::FUN_48e510(int a, int b)
{
    a34 = a;
    a38 = b;
}

void Obj_48e510::FUN_4edcc0(int a, int b)
{
    a4 = a;
    a8 = b;
}

extern char g_842199;

void FUN_4afec0()
{
    if (g_842199)
        g_842199 = 0;
}

extern int g_8421d4;
void FUN_47d950(int);

void FUN_4b02b0()
{
    if (g_8421d4)
        FUN_47d950(g_8421d4);
}

struct Obj_50b4d0
{
    int pad[3];
    int ac;
    int a10;

    void FUN_50b4d0();
    void FUN_50edb0();
};

void Obj_50b4d0::FUN_50b4d0()
{
    FUN_49a650();
    ac = 0;
}

void Obj_50b4d0::FUN_50edb0()
{
    FUN_49a650();
    a10 = 0;
}

KEEP_FUNCTION(FUN_4f0910)
KEEP_FUNCTION(FUN_4f65a0)
KEEP_FUNCTION(FUN_515ee0)
KEEP_FUNCTION(FUN_423f10)
KEEP_METHOD(int, Obj_440dc0, FUN_440dc0, ())
KEEP_METHOD(void, Obj_454200, FUN_454200, ())
KEEP_METHOD(void, Obj_48e510, FUN_48e510, (int, int))
KEEP_METHOD(void, Obj_48e510, FUN_4edcc0, (int, int))
KEEP_METHOD(void, Obj_50b4d0, FUN_50b4d0, ())
KEEP_METHOD(void, Obj_50b4d0, FUN_50edb0, ())

struct Obj_4464f0
{
    char pad[0x408];
    int count;

    void FUN_4464f0();
};

void Obj_4464f0::FUN_4464f0()
{
    if (count)
        count--;
}

extern int g_7c27f0;
extern int g_7c27f4;
extern int g_7c27f8;

void FUN_448ab0()
{
    g_7c27f8 = 0;
    g_7c27f0 = 0;
    g_7c27f4 = 0;
}

void FUN_449f80()
{
    g_7d26a8[0] = 0;
    g_7d26a8[1] = 0;
    g_7d26a8[2] = 0;
}

extern int g_7d33bc;
extern int g_7d33c4;

void FUN_44bf10()
{
    g_7d33bc = 0;
    g_7d33c4 = 0;
    g_7d3188_obj = 0;
}

void FUN_4518c0()
{
    *(int *)&g_7d3a10[0] = 0;
    *(int *)&g_7d3a10[1] = 0;
    *(int *)&g_7d3a10[2] = 0;
}

void FUN_452c90(int v)
{
    g_63960c->total += v;
}

struct Obj_46ca40
{
    int pad;
    unsigned char b4;
    char pad5[3];
    unsigned int a8;
};

bool FUN_46ca40(Obj_46ca40 *o)
{
    if (!(o->b4 & 0x20))
        return false;
    return (o->a8 & 0x40000000) ? true : false;
}

struct Obj_48d600_v
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Obj_48d600b
{
    char pad[0x960];
    Obj_48d600_v inner;

    int FUN_48d600();
};

int Obj_48d600b::FUN_48d600()
{
    inner.v2();
    return 0;
}

struct Obj_48e550
{
    char pad[0x34];
    int a;
    int b;

    void FUN_48e550(int *out);
};

void Obj_48e550::FUN_48e550(int *out)
{
    out[0] = a;
    out[1] = b;
}

int Reader_491860::FUN_48ffd0()
{
    int v;
    FUN_491860((char *)&v, 4);
    return v;
}

char Reader_491860::FUN_430780()
{
    char v;
    FUN_491860(&v, 1);
    return v;
}

extern int g_67e710[];
extern int g_67e6b8;

void FUN_495840(int i)
{
    g_67e6b8 = g_67e710[i];
}

void FUN_49e4d0(int v)
{
    FUN_4035f0()->FUN_4440f0(v);
}

void FUN_42dfb0(int);
void FUN_4401d0(int);
void FUN_45bd30(int, int, int);

void FUN_49e810()
{
    FUN_42dfb0(0x13);
    FUN_4401d0(3);
}

void FUN_5217c0()
{
    FUN_45bd30(0xe8, 0x3c, 9);
}

struct Obj_4303c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    int FUN_48d600();
    int FUN_4303c0();
};

int Obj_4303c0::FUN_4303c0()
{
    FUN_48d600();
    v3();
    return 0;
}

extern int g_780250;

void FUN_43f920(int v)
{
    g_780250 -= v;
}

struct Obj_x4
{
    int pad;
    int a4;
    char pad2[0x38];
    int a40;
};
extern Obj_x4 *g_7d31dc;
extern Obj_x4 *g_7d3188_x;

int FUN_44be10()
{
    if (g_7d31dc)
        return g_7d31dc->a4;
    return 15;
}

int FUN_495860()
{
    if (g_83637c)
        return ((Obj_x4 *)g_83637c)->a40;
    return 4;
}

extern char g_7d2da0[];
extern char g_7d3190[];
extern char g_7d3124[];
extern char g_7d3178[];

char *FUN_44bed0(int sel)
{
    return !sel ? g_7d2da0 : g_7d3190;
}

char *FUN_44bef0(int sel)
{
    return !sel ? g_7d3124 : g_7d3178;
}

extern int g_7d3650[][4];
extern int g_7d3748[][4];

int FUN_450610(int a, int b)
{
    return g_7d3650[a][b];
}

int FUN_450630(int a, int b)
{
    return g_7d3748[a][b];
}

struct Obj_7f1888
{
    char pad[0x14];
    char b14;
    char pad15[0x14];
    char b29;
};
extern int g_7df34c;
extern Obj_7f1888 *g_7f1888;

void FUN_455710()
{
    if (g_7df34c)
        g_7f1888->b14 = 1;
}

struct BlockA0
{
    char bytes[0xa0];
};
extern BlockA0 *g_80fb00;

BlockA0 *FUN_477330(int i)
{
    return &g_80fb00[i];
}

void FUN_456e30();
int FUN_4774a0();

void FUN_496440()
{
    if (g_780258 == 4)
        FUN_456e30();
    else
        FUN_4774a0();
}

void FUN_4ef4f0(int v)
{
    g_84bcf8 += v;
}

KEEP_METHOD(void, Obj_4464f0, FUN_4464f0, ())
KEEP_FUNCTION(FUN_452c90)
KEEP_METHOD(int, Obj_48d600b, FUN_48d600, ())
KEEP_METHOD(void, Obj_48e550, FUN_48e550, (int *))
KEEP_METHOD(int, Reader_491860, FUN_48ffd0, ())
KEEP_METHOD(char, Reader_491860, FUN_430780, ())
KEEP_FUNCTION(FUN_495840)
KEEP_FUNCTION(FUN_49e4d0)
KEEP_METHOD(int, Obj_4303c0, FUN_4303c0, ())
KEEP_FUNCTION(FUN_43f920)
KEEP_FUNCTION(FUN_44bed0)
KEEP_FUNCTION(FUN_44bef0)
KEEP_FUNCTION(FUN_450610)
KEEP_FUNCTION(FUN_450630)
KEEP_FUNCTION(FUN_477330)
KEEP_FUNCTION(FUN_4ef4f0)

extern int *g_84d6cc[];

int FUN_4f03e0(int i)
{
    int *p = g_84d6cc[i];
    if (!p)
        return (int)p;
    return *p;
}

void FUN_4f5a60(int, int);

// NONMATCHING: the EXE calls instead of tail-jumping.
void FUN_4f5340(int a, int b)
{
    FUN_4f5a60(a, b);
}

struct Releasable
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

int FUN_411b20(Releasable *o)
{
    if (o)
        o->Release();
    return 1;
}

extern void *(*g_753d2c)(int);

void *FUN_4231b0(int, int a, int b)
{
    return g_753d2c(a * b);
}

extern int g_95b21c;
extern int g_76f7e4;

void FUN_42c820(int a, int b)
{
    g_95b21c = a;
    g_76f7e4 = b;
}

extern int g_95b224;
void FUN_42e0b0();

extern int g_780274;
extern int g_78025c;

void FUN_43f8c0(int v)
{
    g_780274 = 1;
    g_78025c = v;
}

struct Inner_7d3188b
{
    char pad[0x7c];
    short w7c;
};

struct Obj_7d3188b
{
    char pad[0x14];
    Inner_7d3188b *a14;
};
extern Obj_7d3188b *g_7d3188_b;

extern int g_7f1930;
extern int g_7f1884;

int FUN_4556f0()
{
    return g_7f1930 == g_7f1884;
}

extern unsigned char g_7df10e;
extern int g_7df1ac;

int FUN_455b20()
{
    if (!g_7df34c)
        return 0;
    return g_7df10e;
}

int FUN_455b40()
{
    return !g_7df34c ? 1 : g_7df1ac;
}

struct Block28
{
    int v[40];
};

struct Obj_465200
{
    Block28 data;

    void FUN_465200(const Block28 *src);
};

void Obj_465200::FUN_465200(const Block28 *src)
{
    data = *src;
}

void FUN_428940(int, int);

struct Obj_465770
{
    int pad[2];
    int a8;

    void FUN_465770(int v);
};

void Obj_465770::FUN_465770(int v)
{
    FUN_428940(a8, v);
}

extern int g_7f9460_slots[];

int FUN_46c4e0(int i)
{
    if (i < 0x18)
        return g_7f9460_slots[i];
    return 0;
}

void FUN_47cf40(int, int);
void FUN_47d8b0();

void FUN_47d950(int v)
{
    FUN_47cf40(v, 1);
    FUN_47d8b0();
}

struct Obj_4c5530
{
    char pad[0x34];
    Obj_51bc30 inner;
    char pad2[0x14c - 0x34 - sizeof(Obj_51bc30)];
    char b14c;
    char b14d;
    char pad3[0x1ec - 0x14e];
    char b1ec;

    void FUN_4c5530();
    void FUN_4cdd50();
    void FUN_4d8fd0();
    void FUN_4d8ff0();
};

void Obj_4c5530::FUN_4c5530()
{
    inner.FUN_51bc30();
    b14c = 0;
}

void Obj_4c5530::FUN_4cdd50()
{
    inner.FUN_51bc30();
    b1ec = 0;
}

void Obj_4c5530::FUN_4d8fd0()
{
    inner.FUN_51bc30();
    b14d = 0;
}

void Obj_4c5530::FUN_4d8ff0()
{
    inner.FUN_51bc30();
    b14d = 1;
}

struct Obj_4dd190
{
    char pad[0x38];
    VirtualInner inner;

    void FUN_4dd190();
};

void Obj_4dd190::FUN_4dd190()
{
    inner.v2();
    inner.v3();
}

struct Obj_4dfcf0
{
    char pad[0x38];
    Inner_4eda60 inner;
    char pad2[0x1b63 - 0x39];
    char b1b63;

    void FUN_4dfcf0();
};

void Obj_4dfcf0::FUN_4dfcf0()
{
    inner.FUN_4eda60();
    b1b63 = 1;
}

struct VirtualWidget
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    int FUN_48cbb0();
};

struct Obj_4e5d50
{
    char pad[0x34];
    VirtualWidget inner;

    void FUN_4e5d50();
};

void Obj_4e5d50::FUN_4e5d50()
{
    inner.v3();
    inner.FUN_48cbb0();
}

extern float g_8514a4_values[];

void FUN_505370(int i, float v)
{
    g_8514a4_values[i] = v;
}

struct Obj_4182b0
{
    int a0;
    int a4;
    int a8;
    int ac;
    int pad[3];
    int a1c;
};

void FUN_4182b0(Obj_4182b0 *o)
{
    o->a0 = 0;
    o->a1c = 0;
    o->ac = 0;
    o->a8 = 0;
    o->a4 = 0;
}

int FUN_4211d0(char *p)
{
    FUN_440cd0((int *)(p + 0x98));
    return 0;
}

void FUN_42c840()
{
    g_95b21c = 0;
    g_76f7e4 = 0x280;
}

struct Obj_438dc0
{
    char pad[0x4c];
    int a4c;
    int a50;
    char b54;

    void FUN_438dc0();
    void FUN_48f900();
};

void Obj_438dc0::FUN_438dc0()
{
    FUN_48f900();
    a4c = 0;
    b54 = 0;
    a50 = 0;
}

extern int g_7b11bc;
extern int g_7b11a8[];

KEEP_FUNCTION(FUN_4f03e0)
KEEP_FUNCTION(FUN_411b20)
KEEP_FUNCTION(FUN_4231b0)
KEEP_FUNCTION(FUN_42c820)
KEEP_FUNCTION(FUN_43f8c0)
KEEP_METHOD(void, Obj_465200, FUN_465200, (const Block28 *))
KEEP_METHOD(void, Obj_465770, FUN_465770, (int))
KEEP_FUNCTION(FUN_46c4e0)
KEEP_FUNCTION(FUN_47d950)
KEEP_METHOD(void, Obj_4c5530, FUN_4c5530, ())
KEEP_METHOD(void, Obj_4c5530, FUN_4cdd50, ())
KEEP_METHOD(void, Obj_4c5530, FUN_4d8fd0, ())
KEEP_METHOD(void, Obj_4c5530, FUN_4d8ff0, ())
KEEP_METHOD(void, Obj_4dd190, FUN_4dd190, ())
KEEP_METHOD(void, Obj_4dfcf0, FUN_4dfcf0, ())
KEEP_METHOD(void, Obj_4e5d50, FUN_4e5d50, ())
KEEP_FUNCTION(FUN_505370)
KEEP_FUNCTION(FUN_4182b0)
KEEP_FUNCTION(FUN_4211d0)
KEEP_METHOD(void, Obj_438dc0, FUN_438dc0, ())

struct SoundBank;
extern SoundBank *g_95b24c_bank;
long FUN_412880(SoundBank *, int);

void FUN_401050()
{
    if (g_95b24c_bank)
        FUN_412880(g_95b24c_bank, -1);
}

int FUN_401030(int)
{
    if (g_95b24c_bank)
        FUN_412880(g_95b24c_bank, -1);
    return 1;
}
KEEP_FUNCTION(FUN_401030)

extern int g_7b11c0;
extern int g_7b1194[];

int FUN_440d70()
{
    int v = g_7b1194[g_7b11c0];
    g_7b11c0--;
    return v;
}

struct Obj_4464b0
{
    int pad[2];
    int a8[1][8];
    int pad2[2];
    char pad3[0x408 - 0x30];
    int row;

    int FUN_4464b0(signed char k);
    int FUN_4464d0(signed char k);
};

int Obj_4464b0::FUN_4464b0(signed char k)
{
    return ((int (*)[8])((char *)this + 0x18))[row][k];
}

int Obj_4464b0::FUN_4464d0(signed char k)
{
    return a8[row][k];
}

void FUN_4518a0()
{
    *(int *)&g_7d3a10[0] = 1;
    *(int *)&g_7d3a10[1] = 1;
    *(int *)&g_7d3a10[2] = 1;
}

struct Global_7f9460b
{
    int FUN_4fb870(int, int);
    int FUN_4fc390(int, int);
};
extern Global_7f9460b g_7f9460_b;

int FUN_46c390(int a, int b)
{
    return g_7f9460_b.FUN_4fb870(a, b);
}

int FUN_46c450(int a, int b)
{
    return g_7f9460_b.FUN_4fc390(a, b);
}

struct Obj_79f010_x
{
    char pad[0x7c];
    int a7c;
};


struct Obj_492b50
{
    char pad[0x34];
    Inner_4eda60 a;
    char pad2[0x70 - 0x35];
    VirtualInner b;

    void FUN_492b50();
    void FUN_4c6f90();
};

void Obj_492b50::FUN_492b50()
{
    a.FUN_4eda60();
    b.v4();
}

struct Obj_4c6f90
{
    char pad[0x34];
    Inner_4ed3e0 a;
    char pad2[0x70 - 0x35];
    VirtualInner b;

    void FUN_4c6f90();
};

void Obj_4c6f90::FUN_4c6f90()
{
    a.FUN_4ed3e0();
    b.v3();
}

struct Obj_4e8070
{
    char pad[0x3c];
    Inner_4eda60 a;
    char pad2[0x7c - 0x3d];
    VirtualInner b;

    void FUN_4e8070();
};

void Obj_4e8070::FUN_4e8070()
{
    a.FUN_4eda60();
    b.v4();
}

extern char *g_842824;
extern int g_84284c;
extern char g_5c6a90[];

int __cdecl FUN_4f4680(const void *a, const void *b)
{
    return **(const unsigned short **)a - **(const unsigned short **)b;
}

extern int g_6af268[][3];

extern int g_95aec4;
extern int g_7398d4;

void FUN_404030(int v)
{
    if (v != g_95aec4 - 1)
        g_7398d4 = v;
}

struct D3DXVECTOR3
{
    float x, y, z;
};
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformCoord(D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXMATRIX *);
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformNormal(D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXMATRIX *);

extern int g_957aa0;
extern int g_957a6c[];
int FUN_42e030(int i);

// NONMATCHING: register choice (ecx for the table pointer in the EXE).
int FUN_43d4a0(int i)
{
    Table_780140 *t = g_780140[i];
    int r = 0;
    if (t)
        r = t->count - 1;
    return r;
}

void FUN_44baa0(int v)
{
    if (v == 0)
        FUN_4249f0(0x86);
}

void FUN_44bac0(int v)
{
    if (v == 0)
        FUN_4249f0(0x89);
}

void FUN_44bc40(int v)
{
    if (v == 0)
        FUN_4249f0(0x85);
}

struct Block78
{
    int v[30];
};
extern Block78 g_7d2de0;
extern Block78 g_7d30a8;

void FUN_44c0b0()
{
    g_7d30a8 = g_7d2de0;
}

extern PairTable g_7de418_pairs;

void FUN_456d20(unsigned int mask)
{
    g_7de418_pairs.FUN_456820(mask, g_7f1938);
}

struct Global_7de418c
{
    char FUN_4569d0(int);
};
extern Global_7de418c g_7de418_c;

int FUN_456de0(int v)
{
    return g_7de418_c.FUN_4569d0(v) != 0;
}

void FUN_457a40(int i, float v)
{
    g_7de418_entries[i].f24 = v;
}

KEEP_FUNCTION(FUN_440d70)
KEEP_METHOD(int, Obj_4464b0, FUN_4464b0, (signed char))
KEEP_METHOD(int, Obj_4464b0, FUN_4464d0, (signed char))
KEEP_FUNCTION(FUN_46c390)
KEEP_FUNCTION(FUN_46c450)
KEEP_METHOD(void, Obj_492b50, FUN_492b50, ())
KEEP_METHOD(void, Obj_4c6f90, FUN_4c6f90, ())
KEEP_METHOD(void, Obj_4e8070, FUN_4e8070, ())
KEEP_FUNCTION(FUN_4f4680)
KEEP_FUNCTION(FUN_404030)
KEEP_FUNCTION(FUN_44baa0)
KEEP_FUNCTION(FUN_44bac0)
KEEP_FUNCTION(FUN_44bc40)
KEEP_FUNCTION(FUN_456d20)
KEEP_FUNCTION(FUN_456de0)
KEEP_FUNCTION(FUN_457a40)

struct Obj_434c60
{
    int pad;
    Inner_48f8e0 inner;
    char pad2[0x3e0 - 0x10];
    int a3e0;
    int a3e4;
    char pad3[0x16b8 - 0x3e8];
    int a16b8;
    int a16bc;
    int pad16c0;
    int a16c4;
    char pad16c8[5];
    char b16cd;
    char pad16ce[2];
    int a16d0;
    int pad16d4[2];
    int a16dc;

    void FUN_434c60(int mode);
    void FUN_434bc0(int a, int b);
    void FUN_434c10(int a, int b);
};

void Obj_434c60::FUN_434c60(int mode)
{
    if (mode == 0)
        a16d0 = 3;
    else if (mode == 1)
        a16d0 = 4;
    a16b8 = a3e0;
    a16bc = a3e4;
    b16cd = 0;
    a16c4 = mode;
    a16dc = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
}

KEEP_METHOD(void, Obj_434c60, FUN_434c60, (int))

struct Obj_441130
{
    char pad[0x261];
    char b261;
    char b262;
    char pad263;
    int a264;
    int a268;
    float f26c;
    int a270;
    int a274;
    float f278;
    int a27c;
    int a280;

    void FUN_441130();
};

void Obj_441130::FUN_441130()
{
    if (b262 && !b261)
        return;
    a268 = a264;
    f26c = 1.0f;
    a274 = a270;
    f278 = 1.0f;
    a280 = a27c;
    a27c = 0;
    b262 = 1;
    b261 = 0;
}

struct Entry_7d2620
{
    int value;
    int pad[2];
};
extern Entry_7d2620 g_7d2620[];

void FUN_448fd0(unsigned int mask, int value)
{
    if (mask & 1)
        g_7d2620[0].value = value;
    if (mask & 2)
        g_7d2620[1].value = value;
    if (mask & 4)
        g_7d2620[2].value = value;
    if (mask & 8)
        g_7d2620[3].value = value;
    if (mask & 0x10)
        g_7d2620[4].value = value;
    if (mask & 0x20)
        g_7d2620[5].value = value;
    if (mask & 0x40)
        g_7d2620[6].value = value;
    if (mask & 0x80)
        g_7d2620[7].value = value;
    if (mask & 0x100)
        g_7d2620[8].value = value;
}

struct Entry_7e16f8
{
    int a0;
    unsigned int a4;
    char pad8[6];
    short we;
    char rest[0x85c - 0x10];
};
extern Entry_7e16f8 g_7e16f8[];

struct Obj_455150
{
    int index;
    char pad[0xb58 - 4];
    int ab58;
    char pad2[0xc5c - 0xb5c];
    unsigned int flags;
    char pad3[0xdc8 - 0xc60];
    char bdc8;
    char pad4[3];
    int adcc;
    short wdd0;
};

void FUN_455150(Obj_455150 *o)
{
    Entry_7e16f8 *e = &g_7e16f8[o->index - 8];
    o->wdd0 = e->we;
    o->adcc = e->a0;
    o->bdc8 = (e->a4 >> 3) & 0xf;
    if (!(e->a4 & 1))
        o->flags |= 1;
    else
        o->flags &= ~1u;
    if (e->a4 & 4)
        o->ab58 = 0x12;
}

int FUN_428460(int, int, int, int, int);
extern int g_84288c;
extern int g_8428b0;
extern int g_8428b4;
extern int g_8428a0;
extern int g_8428a4;
extern int g_8428a8;
extern int g_8428ac;
extern int g_842894;
extern int g_842898;

void FUN_4b8840()
{
    g_84288c = FUN_428460(0x2e0046, 2, 0, 0, 0);
    g_8428b0 = FUN_428460(0x2e0055, 3, 1, 0, 10);
    g_8428b4 = 0;
    g_8428a0 = 0;
    g_8428a4 = 0;
    g_8428a8 = 0;
    g_8428ac = 0;
    g_842894 = 0;
    g_842898 = -1;
    FUN_4b7630();
}

KEEP_METHOD(void, Obj_441130, FUN_441130, ())
KEEP_FUNCTION(FUN_448fd0)
KEEP_FUNCTION(FUN_455150)

struct Obj_4df7b0
{
    int a0;
    char pad[0x38];
    VirtualInner inner;

    int FUN_4df7b0(int state);
    void FUN_4ed250();
    void FUN_4ed2a0();
};

int Obj_4df7b0::FUN_4df7b0(int state)
{
    inner.v2();
    switch (state)
    {
    case 0:
        return (a0 != 0) + 1;
    case 1:
        return 2;
    case 2:
        FUN_4ed250();
        return 0;
    case 4:
        FUN_4ed2a0();
        break;
    }
    return 0;
}

void FUN_4ef460(char a, char b, char c, char d, char e, char f)
{
    if (a)
        g_84bcf8 += 25;
    if (b)
        g_84bcf8 += 10;
    if (c)
        g_84bcf8 += 10;
    if (d)
        g_84bcf8 += 25;
    if (e)
        g_84bcf8 += 15;
    if (f)
        g_84bcf8 += 15;
}

KEEP_METHOD(int, Obj_4df7b0, FUN_4df7b0, (int))
KEEP_FUNCTION(FUN_4ef460)

struct QueueItem
{
    int pad;
    QueueItem *next;
};

struct Queue
{
    QueueItem *head;
    void *semaphore;
};

extern "C" __declspec(dllimport) DWORD __stdcall WaitForSingleObject(void *, DWORD);
extern "C" __declspec(dllimport) int __stdcall ReleaseSemaphore(void *, long, long *);

QueueItem *FUN_4243c0(Queue *q, QueueItem *item)
{
    if (q->semaphore && WaitForSingleObject(q->semaphore, 0xffffffff) != 0)
        return 0;
    QueueItem **link = &q->head;
    for (QueueItem *it = q->head; it; it = *link)
    {
        if (it == item)
        {
            *link = item->next;
            item->next = 0;
            if (q->semaphore)
                ReleaseSemaphore(q->semaphore, 1, 0);
            return item;
        }
        link = &it->next;
    }
    if (q->semaphore)
        ReleaseSemaphore(q->semaphore, 1, 0);
    return 0;
}

struct FileRequest
{
    const char *name;
    int a;
    int b;
    int c;
    int d;
    int compressed;
    int arg;
};
void FUN_44fd20(FileRequest *);

void FUN_44fd80(const char *name, int arg)
{
    FileRequest req;
    req.name = name;
    req.a = 0;
    req.b = 0;
    req.c = 0;
    req.d = 0;
    req.compressed = strcmp(&name[strlen(name) - 3], ".sz") != 0;
    req.arg = arg;
    FUN_44fd20(&req);
}

struct RaceEntry
{
    char pad[8];
    int id;
    char pad0c[0x1c];
    int a28;
    char pad2c[0x10];
    int a3c;
    int a40;
    int a44;
    char pad48[0x10];
    int a58;
    char b5c;
    char pad5d[0xf];
};
extern RaceEntry g_7de418_race[];
extern unsigned int g_7de418_count;

inline int FindRaceEntry(int id)
{
    for (unsigned int i = 0; i < g_7de418_count; i++)
    {
        if (id == g_7de418_race[i].id)
            return i;
    }
    return -1;
}

void FUN_4578d0(int a, int b, int, int id, int c)
{
    int i = FindRaceEntry(id);
    g_7de418_race[i].a28 = a;
    g_7de418_race[i].a40 = c;
    g_7de418_race[i].b5c = 1;
    g_7de418_race[i].a3c = 0;
    g_7de418_race[i].a44 = b;
    g_7de418_race[i].a58 = g_7f1938;
}

extern unsigned char g_79fb4a;
void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_440240();
void FUN_4489c0();
void FUN_42dfd0();
void FUN_429a10();
int FUN_45aef0();
void FUN_427630();

void FUN_49f2f0()
{
    if (g_79fb4a & 3)
        FUN_49a650();
    FUN_428600();
    FUN_44fd00();
    FUN_42ebf0();
    FUN_4489f0();
    FUN_440240();
    FUN_4489c0();
    FUN_42dfd0();
    FUN_429a10();
    FUN_45aef0();
    FUN_487240();
    FUN_401050();
    FUN_427630();
    FUN_40ec60(0);
    FUN_4401d0(3);
    FUN_440110(3, 0x49);
}

KEEP_FUNCTION(FUN_44fd80)
KEEP_FUNCTION(FUN_4578d0)

struct Entry34
{
    int value;
    char rest[0x30];
};
extern Entry34 g_84cec8[40];
extern int g_84d700[];

void FUN_4f0dd0()
{
    for (int k = 0; k < 40; k++)
        g_84cec8[k].value = 0;
    g_84d8f0 = 0;
    for (int i = 0; i < 10; i++)
        g_84d700[i * 13] = 0;
    *(int *)((char *)g_84d700 + 0x1e0) = 0;
}

struct Msg_513590
{
    char a;
    char b;
    short c;
    int d;
    int e;
    int f;
    int g;
};
void FUN_513590(Msg_513590 *, int);
void FUN_5134c0(int, int, int);

struct Src_513650
{
    short w0;
    short pad;
    int x4;
};

void FUN_513650(const Src_513650 *s, int arg)
{
    Msg_513590 m;
    memset(&m, 0, sizeof(m));
    m.a = 1;
    m.b = 0x3c;
    m.c = s->w0;
    m.e = s->x4;
    m.f = s->x4;
    m.g = s->x4;
    FUN_513590(&m, arg);
    FUN_5134c0(m.f, m.g, arg);
}

extern __int64 g_65f0f0_pairs[][8];

struct Obj_4378c0
{
    int pad;
    Inner_48f8e0 inner;
    int pad10[2];
    __int64 value;
    int pad20;
    Obj_525f80 *a24;
    int pad28[3];
    int a34;
    int a38;

    bool FUN_4378c0(int index);
};

bool Obj_4378c0::FUN_4378c0(int index)
{
    if (g_65f0f0_pairs[index][0] == 0)
        return false;
    __int64 *p = &g_65f0f0_pairs[index][0];
    a34 = 1;
    if (a24)
    {
        a24->FUN_525f80();
        a24 = 0;
    }
    value = *p;
    a38 = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
    return true;
}

extern int g_7d2d68[];
extern int g_7d28cc[];
int *FUN_449fb0();

// NONMATCHING: register allocation (ebx holds zero in the EXE).
void FUN_44a080()
{
    int i;
    for (i = 0; i < 3; i++)
    {
        g_7d26c4[i] = 0;
        g_7d2d68[i] = 0;
        g_7d28cc[i] = 0;
    }
    for (i = 0; i < 3; i++)
    {
        int *a = FUN_451890(i);
        int *b = FUN_449fa0(i);
        *a = 0;
        *b = 0;
    }
    *FUN_449fb0() = 0;
}

KEEP_FUNCTION(FUN_513650)
KEEP_METHOD(bool, Obj_4378c0, FUN_4378c0, (int))

struct Obj_402890
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual char v3(int);
    char b4;
    char pad[7];
    Releasable *resource;

    bool FUN_402890();
};
extern int g_8606e8;

bool Obj_402890::FUN_402890()
{
    if (g_8606e8 && resource)
    {
        if (v3(0))
        {
            resource->Release();
            resource = 0;
        }
    }
    b4 = 0;
    return true;
}

struct Entry_40dfd0
{
    unsigned short id;
    char pad[4];
    unsigned char type;
    unsigned char value;
};

bool FUN_40dfd0(const Entry_40dfd0 *e, unsigned int value)
{
    if (e)
    {
        while (e->id != 0xff)
        {
            if (e->type == 5 && e->value == value)
                return true;
            e++;
        }
        return false;
    }
    return true;
}

struct Table_956d88
{
    int type;
    int pad;
    int *items;
    char rest[0x2c - 0xc];
};
extern Table_956d88 g_956d88[];

int FUN_42a030(int id)
{
    int hi = (id >> 16) & 0xffff;
    if (hi < 0 || hi >= 0x4b)
        return 0;
    Table_956d88 *t = &g_956d88[hi];
    if (t->type != 2)
        return 0;
    return t->items[id & 0xffff];
}

extern int g_988ed0;
extern int g_7d689c;
extern int g_7d6898;
struct Entry90
{
    int value;
    char rest[0x8c];
};
extern Entry90 g_7dbdd8[];
extern Obj_491e60 g_988eb4;

void __stdcall FUN_430700(int i, int)
{
    g_988ed0 = i;
    g_7d689c = g_7dbdd8[i].value;
    g_7d6898 = 0xa1ef;
    g_988eb4.FUN_491e60();
}

extern int g_78026c;
extern int g_780268;
extern int g_780244;
extern int g_780264;

void FUN_43f880()
{
    g_780274 = 1;
    g_78025c = 0;
    g_78026c = 0;
    g_780268 = 0;
    g_780258 = 1;
    g_78024c = 0;
    g_780244 = 0;
    g_780264 = 0;
}

void FUN_440330(int start, int count)
{
    for (int i = start; i < start + count; i++)
    {
        unsigned char f = g_79fb48[i];
        if (f & 1)
            f &= ~1;
        else if (f & 2)
            f = f & ~2 | 4;
        else
            continue;
        g_79fb48[i] = f;
    }
}

struct Obj_446010
{
    int first;
    int pad;
    int current;
    int count;
    char loop;

    void FUN_446010();
};

void Obj_446010::FUN_446010()
{
    if (current < first + count)
    {
        current++;
        FUN_4249f0(1);
    }
    else if (loop)
    {
        current = first;
        FUN_4249f0(1);
    }
}

KEEP_METHOD(bool, Obj_402890, FUN_402890, ())
KEEP_FUNCTION(FUN_42a030)
KEEP_FUNCTION(FUN_430700)
KEEP_FUNCTION(FUN_440330)
KEEP_METHOD(void, Obj_446010, FUN_446010, ())

struct Obj_4474e0
{
    char pad[0x28];
    unsigned char bits[16];

    bool FUN_4474e0(int bit);
    bool placeholder_4474e0(int bit);
};

bool Obj_4474e0::placeholder_4474e0(int bit)
{
    if (bits[bit / 8] & (unsigned char)(1 << bit % 8))
        return true;
    return false;
}

bool FUN_48b310();

struct Entry78
{
    int value;
    char rest[0x74];
};
extern Entry78 *g_7d33bc_table;

struct Obj_7d3188c
{
    char pad[0x28];
    int index;
};
extern Obj_7d3188c *g_7d3188_c;

int FUN_44c9c0()
{
    if (FUN_48b310() && FUN_48b350())
        return 0x42;
    int i = g_7d3188_c->index;
    if (i == -1)
        return 0x42;
    return g_7d33bc_table[i].value;
}

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cc00(int, int);
void FUN_42cce0(void *);
extern char g_5a917c[];

void FUN_4550f0()
{
    FUN_42ca60(1);
    FUN_42ccb0(5);
    FUN_42c360(4);
    FUN_42cc00(0x140, 0x190);
    FUN_42cce0(g_5a917c);
}

void FUN_4285a0(int);

struct Obj_465250b
{
    int pad[2];
    int handle;
    int pad2[6];
    int a24;
    int a28;
    int a2c;

    void FUN_465250();
};

void Obj_465250b::FUN_465250()
{
    if (handle != -1)
    {
        if (!a24)
            FUN_4285a0(handle);
        handle = -1;
        a2c = 0;
        a28 = 0;
    }
}

extern int g_7f91d4[];
extern int g_7f8f00[][15][4];

int FUN_467840(signed char a, int b, int c)
{
    if (g_7f8ef0)
        return g_7f91d4[c];
    return g_7f8f00[a][b][c];
}

struct Entry14
{
    int pad[4];
    int index;
};
extern int g_80fb2c;
extern Entry14 *g_80fb1c;

// NONMATCHING: branch layout (early return first in the EXE).
BlockA0 *FUN_477dc0(unsigned char i)
{
    if (i < g_80fb2c)
    {
        Entry14 *e = &g_80fb1c[i];
        int k = e->index;
        if (k >= 0)
            return &g_80fb00[k];
    }
    return 0;
}

struct Item_48bf80
{
    int id;
    int state;
    int pad;
};

struct Obj_48bf80
{
    char pad[0x14];
    Item_48bf80 items[3];

    bool FUN_48bf80(int id);
};

bool Obj_48bf80::FUN_48bf80(int id)
{
    for (int i = 0; i < 3; i++)
    {
        if (items[i].id == id)
            return (char)(items[i].state == 3);
    }
    return false;
}

KEEP_METHOD(bool, Obj_4474e0, placeholder_4474e0, (int))
KEEP_METHOD(void, Obj_465250b, FUN_465250, ())
KEEP_FUNCTION(FUN_467840)
KEEP_FUNCTION(FUN_477dc0)
KEEP_METHOD(bool, Obj_48bf80, FUN_48bf80, (int))

// NONMATCHING: the EXE keeps a redundant clamp compare (macro shape unknown).
int __stdcall FUN_494070(int t)
{
    if (t < 0)
        return t;
    int r = 4442400 - t;
#define MIN_(a, b) ((a) < (b) ? (a) : (b))
    return r >= 4442400 ? 4442400 : MIN_(r < 0 ? 0 : r, 4442400);
}

float *FUN_440a60(int, int);
void FUN_49a650(int, int);
extern int g_6847a8;
extern int g_842100;

void FUN_4af120()
{
    FUN_40ec60(-1);
    *FUN_440a60(4, 0) = 0.0f;
    g_842100 = 2;
    FUN_49a650(g_6847a8, 1);
}

struct Session_7d68ac
{
    char pad[0x14];
    int limit;
};
extern Session_7d68ac *g_7d68ac_s;
extern int g_659940;

struct Obj_4c73a0
{
    char pad[0x56c];
    int a56c;
    char pad2[0x1a84 - 0x570];
    int a1a84;

    void FUN_4c73a0();
    void FUN_4c85f0();
};

void Obj_4c73a0::FUN_4c73a0()
{
    if (g_7d68ac_s && g_7d68ac_s->limit > a1a84)
    {
        a1a84++;
        g_659940++;
        FUN_4249f0(1);
    }
}

void Obj_4c73a0::FUN_4c85f0()
{
    if (g_7d68ac_s && g_7d68ac_s->limit > a56c)
    {
        a56c++;
        g_659940++;
        FUN_4249f0(1);
    }
}

struct Panel_4dfab0
{
    Inner_4eda60 a;
    char pad[0x3b];
    VirtualInner b;

    void Refresh()
    {
        a.FUN_4eda60();
        b.v4();
    }
};

struct Obj_4dfab0
{
    char pad[0x34];
    Inner_4eda60 a;
    char pad2[0x74 - 0x35];
    VirtualInner b;
    char pad3[0x1324 - 0x78];
    Panel_4dfab0 panel;
    char pad4[0x2718 - 0x1324 - sizeof(Panel_4dfab0)];
    char b2718;

    void FUN_4dfab0();
};

void Obj_4dfab0::FUN_4dfab0()
{
    b2718 = 0;
    a.FUN_4eda60();
    b.v4();
    panel.Refresh();
}

struct Obj_4e63d0
{
    char pad[0x34];
    Inner_4eda60 a;
    char pad2[0x70 - 0x35];
    Obj_465250 b;
    char pad3[0x26f0 - 0x71];
    char b26f0;
    char pad4[3];
    int a26f4;

    void FUN_4e63d0();
};

void Obj_4e63d0::FUN_4e63d0()
{
    a.FUN_4eda60();
    b.FUN_465250();
    FUN_4035f0()->FUN_441130();
    a26f4 = 2;
    b26f0 = 1;
}

void FUN_5206e0(void *);
void FUN_520620(void *, int, int, int);

struct Obj_4f1cf0
{
    int a0;
    char pad[0x50];
    int a54;
    char sub[0x10];

    void FUN_4f1cf0(int a, int b);
};

void Obj_4f1cf0::FUN_4f1cf0(int a, int b)
{
    FUN_5206e0(sub);
    if (a)
    {
        a54 = a;
        FUN_520620(sub, a0, a, b);
    }
}

KEEP_FUNCTION(FUN_494070)
KEEP_METHOD(void, Obj_4c73a0, FUN_4c73a0, ())
KEEP_METHOD(void, Obj_4c73a0, FUN_4c85f0, ())
KEEP_METHOD(void, Obj_4dfab0, FUN_4dfab0, ())
KEEP_METHOD(void, Obj_4e63d0, FUN_4e63d0, ())
KEEP_METHOD(void, Obj_4f1cf0, FUN_4f1cf0, (int, int))

void FUN_486220();
extern int g_95afa8;

struct Entry_9174d8
{
    int a;
    int b;
    int c;
    int pad[6];
    int d;
};
extern Entry_9174d8 g_9174d8[96];

void FUN_41fb10()
{
    FUN_486220();
    g_95afa8 = 0;
    for (unsigned int i = 0; i < 96; i++)
    {
        g_9174d8[i].a = 0;
        g_9174d8[i].b = 0;
        g_9174d8[i].c = 0;
        g_9174d8[i].d = 0;
    }
}

struct Obj_468780
{
    char pad[0x6f8];
    short lo;
    short hi;

    void FUN_468780(int a, int b);
};

void Obj_468780::FUN_468780(int a, int b)
{
    if (b >= 0x100)
        b = 0xff;
    hi = b;
    lo = a > b ? b : a;
}

extern int g_64e190;

BlockA0 *FUN_47da80()
{
    if (g_80fb00 && g_80fb2c > 1)
    {
        if (g_64e190 < 0)
            return FUN_477dc0(1);
        return &g_80fb00[g_64e190];
    }
    return 0;
}

int FUN_43f8f0();
void FUN_43f940(int);
void FUN_4aeef0(int, int, float);

void FUN_48ae50()
{
    if (FUN_43f8f0() == 7)
    {
        FUN_43f940(-1);
        FUN_4aeef0(-1, -1, -1.0f);
        FUN_43f8c0(10);
    }
    else
        FUN_43f8c0(3);
}

bool FUN_48b360()
{
    int v = g_656234;
    if (v >= 30 && v <= 59 || v >= 70 && v <= 74 || v >= 75 && v <= 79 || v == 81 || v == 83)
        return true;
    return false;
}

KEEP_METHOD(void, Obj_468780, FUN_468780, (int, int))

void FUN_450230(int);
char FUN_43f860();
void FUN_4409c0();

struct Global_659930
{
    void FUN_4edce0(int);
};
extern Global_659930 g_659930_obj;

void FUN_492a40()
{
    FUN_450230(7);
    if (FUN_43f860())
        FUN_43f8c0(0x22);
    else
        FUN_43f8c0(0x1b);
    FUN_4409c0();
    g_659930_obj.FUN_4edce0(8);
}

bool FUN_4954b0()
{
    int v = g_836174;
    if (v >= 30 && v <= 59 || v >= 70 && v <= 74 || v >= 75 && v <= 79 || v == 81 || v == 83)
        return true;
    return false;
}

int FUN_428900(int);

void FUN_4999f0()
{
    if (g_67f614 != -1)
    {
        if (FUN_428900(g_67f614) == 0x480000)
            FUN_4285a0(g_67f614);
        g_67f614 = -1;
    }
}

int FUN_43f8e0();
int FUN_4299c0(int);

void FUN_49a920()
{
    FUN_4401d0(0x188);
    if (FUN_43f8e0() != 0x1b && FUN_43f8e0() != 0x1a)
    {
        FUN_42dfb0(0x34);
        FUN_4299c0(0x34);
    }
}

struct Car_4b8ef0
{
    char pad[0x162];
    short w162;
    char pad2[0xe68 - 0x164];
    float fe68;
};

int FUN_4b8ef0(const Car_4b8ef0 *c)
{
    if (c->fe68 > 0.18f)
    {
        int steer = c->w162;
        if (steer > -1500 && steer < 1500)
            return 1;
    }
    return 0;
}

int FUN_4f1260(const char *s)
{
    int h = 0;
    while (*s)
    {
        char c = (char)toupper(*s++);
        h = h * 0x83 + c;
    }
    return h;
}

struct Obj_4f6250
{
    float a, b, c, d;
    int e, f;
    float g, h;
    int i, j;
};

void FUN_4f6250(Obj_4f6250 *o)
{
    o->a = 0.0f;
    o->b = 0.0f;
    o->c = 0.0f;
    o->d = 0.0f;
    o->e = 0;
    o->f = 0;
    o->g = 0.0f;
    o->h = 0.0f;
    o->i = 0;
    o->j = 0;
}

KEEP_FUNCTION(FUN_4b8ef0)
KEEP_FUNCTION(FUN_4f6250)

struct Obj_5071c0
{
    char pad[0x7c];
    Releasable *a7c;
    Releasable *a80;

    void FUN_5071c0();
};

void Obj_5071c0::FUN_5071c0()
{
    if (a80)
    {
        a80->Release();
        a80 = 0;
    }
    if (a7c)
    {
        a7c->Release();
        a7c = 0;
    }
}

extern int g_89b56c;

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixScaling(D3DXMATRIX *, float, float, float);

struct ParticleEntry
{
    int a0;
    int pad[6];
    int a1c;
    char rest[0x7c - 0x20];
};
extern ParticleEntry g_95e030[][64];

struct SoundSlot
{
    short pad;
    unsigned short id;
    int pad2[3];
    SoundBank *bank;
};
extern SoundSlot g_7763e0[577];
extern char g_95b248;

void FUN_42f160(unsigned int id)
{
    if (g_95b248)
    {
        for (int i = 0; i < 577; i++)
        {
            if (g_7763e0[i].id == id && g_7763e0[i].bank)
                FUN_412880(g_7763e0[i].bank, -1);
        }
    }
}

KEEP_METHOD(void, Obj_5071c0, FUN_5071c0, ())

struct Obj_444880
{
    char pad[0xce8];
    int ace8;
    int pad2;
    char bcf0;
    char bcf1;

    void FUN_444880(int v);
    int FUN_4432b0(int);
    void FUN_4447d0(int);
};

void Obj_444880::FUN_444880(int v)
{
    int r = FUN_4432b0(v);
    ace8 = r;
    bcf0 = r != -1;
    bcf1 = 0;
    FUN_4447d0(v);
}

void FUN_44fb20();
int FUN_4488a0();
int FUN_42def0();
int FUN_429960();
int FUN_4f2130();
void FUN_45aec0();

void FUN_44fba0()
{
    FUN_423f30();
    FUN_44fb20();
    if (!FUN_4488a0() && !FUN_42def0() && !FUN_429960() && !FUN_4f2130())
        FUN_45aec0();
}

struct Obj_468dc0
{
    char pad[0x5f4];
    char flags[0x102];
    short count;

    void FUN_468dc0();
};

void Obj_468dc0::FUN_468dc0()
{
    if (count > 0)
    {
        count--;
        FUN_4249f0(0x40);
        flags[count] = 0;
    }
}

void FUN_487b70(const int *index, int a, int b)
{
    Obj_82f5f0 *o = &g_82f5f0[*index];
    o->FUN_4f2320(a, 0, 10.0f);
    o->FUN_4f1e60(b);
}

struct Inner_48e440
{
    void FUN_48e440();
};

struct Obj_48d7e0
{
    char pad[0x38];
    Inner_48e440 a;
    char pad2[0x4d0 - 0x39];
    int a4d0;
    VirtualInner b;
    char pad3[0x960 - 0x4d8];
    VirtualInner c;

    void FUN_48d7e0();
};

void Obj_48d7e0::FUN_48d7e0()
{
    a.FUN_48e440();
    a4d0 = 0;
    b.v4();
    c.v4();
}

extern int g_7d68d8;
extern char g_7d68c7;
extern char g_7d68c8;

struct Obj_494270
{
    int pad;
    Inner_48f8e0 inner;
    int pad2;
    int a14;

    void FUN_494270(int);
};

void Obj_494270::FUN_494270(int)
{
    a14 = 1;
    g_7d68d8 = 2;
    g_7d68c7 = 1;
    g_7d68c8 = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
}

KEEP_METHOD(void, Obj_444880, FUN_444880, (int))
KEEP_METHOD(void, Obj_468dc0, FUN_468dc0, ())
KEEP_FUNCTION(FUN_487b70)
KEEP_METHOD(void, Obj_48d7e0, FUN_48d7e0, ())
KEEP_METHOD(void, Obj_494270, FUN_494270, (int))

extern int g_67f63c;
extern int g_67f640;
extern char g_836ce0;
void FUN_49cdf0();
void FUN_49aed0();

void FUN_49dae0()
{
    FUN_4285a0(g_67f63c);
    FUN_4285a0(g_67f640);
    if (g_836ce0)
    {
        FUN_49cdf0();
        g_836ce0 = 0;
    }
    FUN_49aed0();
}

struct Widget_4e5a90
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    char FUN_48cbb0();
};

struct Obj_4e5a90
{
    char pad[0x34];
    Widget_4e5a90 w;
    char pad2[0x12e4 - 0x38];
    char b12e4;
    char pad3[7];
    Inner_48dda0 inner;

    void FUN_4e5a90();
};

void Obj_4e5a90::FUN_4e5a90()
{
    w.v3();
    if (w.FUN_48cbb0() && !b12e4)
        inner.FUN_48dda0();
}

extern float g_5ced30[];

int FUN_4eeee0(float v)
{
    int found = -1;
    for (int i = 0; i < 24; i++)
    {
        if (g_5ced30[i] > v)
        {
            found = i;
            break;
        }
    }
    return g_6a4080[found];
}

int FUN_44dc50(int);

struct Obj_424b50
{
    char pad[0x68];
    int a68;
};

int FUN_424b50(const Obj_424b50 *o)
{
    if (FUN_48b310() && FUN_48b350())
        return 1;
    int k = FUN_44dc50(o->a68);
    if (k == 12 || k == 25)
        return 1;
    return 0;
}

KEEP_METHOD(void, Obj_4e5a90, FUN_4e5a90, ())
KEEP_FUNCTION(FUN_4eeee0)
KEEP_FUNCTION(FUN_424b50)

struct IntList_441410
{
    int items[32];
    int count;

    void FUN_441410(int index);
};

void IntList_441410::FUN_441410(int index)
{
    count--;
    for (int i = index; i < count; i++)
        items[i] = items[i + 1];
}

struct Entry_7d34d0
{
    int active;
    int state;
    char rest[0x28];
};
extern Entry_7d34d0 g_7d34d0[8];

// NONMATCHING: the EXE keeps the loop test at the top (no rotation).
int FUN_44fb60()
{
    int result = 1;
    Entry_7d34d0 *e = g_7d34d0;
    while (e < &g_7d34d0[8])
    {
        if (e != 0 && e->active && e->state >= 0 && e->state <= 2)
        {
            result = 0;
            break;
        }
        e++;
    }
    return result;
}

struct Entry_7d3a10
{
    int a0;
    int a4;
    float f8;
    float fc;
    float f10;
    unsigned int color;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char pad1b;
};
extern Entry_7d3a10 g_7d3a10_entries[];

void FUN_451800(int i, int a, float b, float c, float d)
{
    Entry_7d3a10 *e = &g_7d3a10_entries[i];
    e->a4 = a;
    e->f8 = b;
    e->fc = c;
    e->f10 = d;
}

void FUN_429530(int, int, float, int, int);
extern short g_7f8a56;

void FUN_45b7d0()
{
    FUN_429530(0x2b0005, 0, 30.0f, 1, 0);
    FUN_429530(0x2b0006, 0, 30.0f, 1, g_7f8a56 - 1);
}

extern char g_7f9208[];
extern char *g_7f9224;

char *FUN_466d20(int i)
{
    if (g_7f8ef0)
        return g_7f9208;
    char *p = g_7f9224;
    if (p)
    {
        p += i * 0x9cac;
        if (*(int *)p == 0x544f484e)
            return p + 0x104;
    }
    return 0;
}

void FUN_4c50e0(int);

struct Obj_4931a0
{
    char pad[0x34];
    Inner_48e440 a;
    char pad2[0x4ac - 0x35];
    Obj_465250 b;
    char pad3[0x22cd - 0x4ad];
    char b22cd;

    void FUN_4931a0();
};

void Obj_4931a0::FUN_4931a0()
{
    a.FUN_48e440();
    b.FUN_465250();
    FUN_4035f0()->FUN_441130();
    FUN_4c50e0(7);
    b22cd = 1;
}

extern int g_836368;
extern int g_836370;
extern char g_836360[];
extern char g_5c1d8c[];
extern char g_5c1d78[];
void FUN_4f12a0(void *, void *, int, int);
int FUN_4f1a90(void *, void *);

void FUN_496130()
{
    g_836368 = 1;
    FUN_4f12a0(g_5c1d8c, g_836360, 0, 0);
    g_836370 = FUN_4f1a90(g_5c1d78, g_836360);
}

KEEP_METHOD(void, IntList_441410, FUN_441410, (int))
KEEP_FUNCTION(FUN_451800)
KEEP_FUNCTION(FUN_466d20)
KEEP_METHOD(void, Obj_4931a0, FUN_4931a0, ())

unsigned char FUN_456d60();

struct Obj_83637c_f
{
    char pad[0x28];
    float f28;
};

int FUN_4961f0()
{
    if (g_780258 == 4)
        return 300 / FUN_456d60() * 60;
    return (int)(((Obj_83637c_f *)g_83637c)->f28 * 60.0f);
}

struct Inner_51c600
{
    void FUN_51c600();
};

struct Obj_4ce3e0
{
    char pad[0x38];
    Obj_51bc30 a;
    char pad2[0x150 - 0x38 - sizeof(Obj_51bc30)];
    Obj_465250 b;
    char pad3[0x1f0 - 0x151];
    Obj_465250 c;
    char pad4[0x292 - 0x1f1];
    char b292;
    char pad5[5];
    Inner_51c600 d;

    void FUN_4ce3e0();
};

void Obj_4ce3e0::FUN_4ce3e0()
{
    a.FUN_51bc30();
    b.FUN_465250();
    c.FUN_465250();
    d.FUN_51c600();
    b292 = 0;
}

struct Obj_4ec290
{
    char pad[0x1a8];
    Inner_4eda60 a;
    char pad2[0x1e4 - 0x1a9];
    VirtualInner b;

    void FUN_4ec290();
};

void Obj_4ec290::FUN_4ec290()
{
    a.FUN_4eda60();
    b.v4();
    FUN_4035f0()->FUN_441130();
    FUN_4c50e0(7);
}

extern int g_84d6cc_slots[];
void FUN_440cc0(int *dst, const int *src);

void FUN_4f03a0(const int *src, int i)
{
    int *slot = &g_84d6cc_slots[i];
    if (*slot)
        FUN_440cd0(slot);
    if (*src)
        FUN_440cc0(slot, src);
}

extern int g_84df18;
extern int g_84def8;
extern int g_84df08;
extern int g_84df14;
extern int g_84defc;
extern int g_84df04;
extern int g_84df00;
extern int g_84df0c;
extern char g_84df38;
extern char g_84df10;

struct Sub34
{
    int a0;
    int a4;
    int a8;
    int ac;
    char rest[0x24];
};

void FUN_4f6b90(Sub34 *s)
{
    s[0].a0 = 0;
    for (int i = 0; i < 4; i++)
    {
        s[i].a8 = 0;
        s[i].ac = -1;
        s[i].a4 = 0;
    }
}

struct Pair_50bad0
{
    int a;
    float f;
};

struct Obj_50bad0
{
    int pad[3];
    int count;

    void FUN_50bad0(const Pair_50bad0 *p);
};

void Obj_50bad0::FUN_50bad0(const Pair_50bad0 *p)
{
    for (count = 0; p[count].f > -50.0f; count++)
        ;
}

KEEP_FUNCTION(FUN_4961f0)
KEEP_METHOD(void, Obj_4ce3e0, FUN_4ce3e0, ())
KEEP_METHOD(void, Obj_4ec290, FUN_4ec290, ())
KEEP_FUNCTION(FUN_4f03a0)
KEEP_METHOD(void, Obj_50bad0, FUN_50bad0, (const Pair_50bad0 *))

struct Obj_437880
{
    int pad;
    Inner_48f8e0 inner;
    int pad10[4];
    Obj_525f80 *a20;
    int pad24[4];
    int a34;
    int a38;
};

void FUN_437880(Obj_437880 *o)
{
    o->a34 = 0;
    if (o->a20)
    {
        o->a20->FUN_525f80();
        o->a20 = 0;
    }
    o->a38 = 0;
    o->inner.FUN_48f8e0();
    o->inner.value = 1;
}

void Obj_440e10::FUN_440e60()
{
    if (top > 0)
    {
        a[top] = 0;
        b[top] = 0;
        top--;
        inner.FUN_4464f0();
    }
}

int __stdcall FUN_448a70(const char *s)
{
    int h = 0;
    while (*s)
    {
        h = h * 0x83 + (char)toupper(*s);
        s++;
    }
    return h;
}

struct Obj_44c8d0
{
    int pad;
    int key;
    int a8;
    int pad0c[2];
    Obj_6a54e0 *mode;
    int pad18;
    int mode_id;
    char rest[0x58];
};
extern Obj_44c8d0 *g_7d33bc_list;
extern int g_7d33c4_n;

Obj_44c8d0 *FUN_44c8d0(int key)
{
    for (int i = 0; i < g_7d33c4_n; i++)
    {
        if (g_7d33bc_list[i].key == key)
            return &g_7d33bc_list[i];
    }
    return 0;
}

extern int g_635f2c;
extern int g_635f30;

int FUN_44c940(int key)
{
    if (key == g_635f2c)
        return g_635f30;
    Obj_44c8d0 *o = FUN_44c8d0(key);
    int v = 0;
    if (o)
        v = o->a8;
    g_635f2c = key;
    g_635f30 = v;
    return v;
}

struct Obj_453e70
{
    char pad[0x14];
    int count;
    unsigned short *items[16];

    unsigned short *FUN_453e70(unsigned int id);
};

unsigned short *Obj_453e70::FUN_453e70(unsigned int id)
{
    for (int i = 0; i < count; i++)
    {
        if (*items[i] == id)
            return items[i];
    }
    return 0;
}

struct Global_988dc8b
{
    void FUN_430630();
};
extern Global_988dc8b g_988dc8_b;
extern char g_988e74;

struct Session_v
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};
extern Session_v *g_7d68ac_v;
void FUN_431b10(int);

void FUN_454100(int mode)
{
    switch (mode)
    {
    case 0:
        g_988dc8_b.FUN_430630();
        g_988e74 = 0;
        g_7d68ac_v->v2();
        break;
    case 1:
        FUN_431b10(1);
        break;
    }
}

extern short g_7f1c9c;
extern short g_7f1c9e;
extern char g_7f1ca0;
extern char g_7f1ca1;
extern char g_7f1ca2;
extern char g_7f1ca3;
char FUN_45c8e0(short, short, int);

void FUN_45c950(short a, short b, char c)
{
    g_7f1c9c = a;
    g_7f1c9e = b;
    g_7f1ca1 = 0;
    g_7f1ca3 = 0;
    g_7f1ca2 = FUN_45c8e0(a, b, 10);
    g_7f1ca0 = c;
}

KEEP_METHOD(void, Obj_440e10, FUN_440e60, ())
KEEP_FUNCTION(FUN_448a70)
KEEP_FUNCTION(FUN_44c940)
KEEP_METHOD(unsigned short *, Obj_453e70, FUN_453e70, (unsigned int))
KEEP_FUNCTION(FUN_454100)

struct Row4
{
    int v[4];
};

struct Obj_4662b0
{
    int pad[2];
    Row4 rows[15];
};
extern Row4 g_7f8f00_rows[][15];

void FUN_4662b0(const Obj_4662b0 *src, int index)
{
    for (int r = 0; r < 15; r++)
        for (int c = 0; c < 4; c++)
            g_7f8f00_rows[index][r].v[c] = src->rows[r].v[c];
}

struct Item_a0
{
    Obj_465250 inner;
    char rest[0x9f];
};

struct Obj_468e00
{
    char pad[0xf0];
    Item_a0 items[7];
    int count;

    void FUN_468e00();
};

void Obj_468e00::FUN_468e00()
{
    for (char i = 0; i < count; i++)
        items[i].inner.FUN_465250();
}

extern char *g_813740;

char FUN_47fcc0(int a, int b)
{
    if (!g_813740)
        return -1;
    char *p = g_813740 + (a * 2 + b) * 0xfd4;
    if (!p)
        return -1;
    if (*(int *)p != 0x544f4851)
        return -1;
    if (*(short *)(p + 0x24) != 0x132)
        return -1;
    return p[0x28];
}

char FUN_47fd00(int a, int b)
{
    if (!g_813740)
        return -1;
    char *p = g_813740 + (a * 2 + b) * 0xfd4;
    if (!p)
        return -1;
    if (*(int *)p != 0x544f4851)
        return -1;
    if (*(short *)(p + 0x24) != 0x132)
        return -1;
    return p[0x31];
}

struct Range_48bcb0
{
    short lo;
    short hi;
    char pad[0x44];
    unsigned char flags;
};

int FUN_48bcb0(const Range_48bcb0 *r, float v)
{
    if (!r || !(r->flags & 2) || r->lo > v || v >= r->hi)
        return 0;
    return 1;
}

void FUN_44c3d0();
void FUN_4f2210();
extern char g_83039c_flag;

struct Obj_48c450
{
    int a0;
    int pad[2];
    int ac;
    int a10;

    void FUN_48c450();
};

void Obj_48c450::FUN_48c450()
{
    a0 = 0;
    a10 = 0;
    ac = 0;
    FUN_4401d0(0x181);
    FUN_440330(8, 0x18);
    g_83039c_flag = 1;
    FUN_44c3d0();
    FUN_44a1a0();
    FUN_4f2210();
}

KEEP_FUNCTION(FUN_47fcc0)
KEEP_FUNCTION(FUN_47fd00)
KEEP_FUNCTION(FUN_48bcb0)
KEEP_METHOD(void, Obj_468e00, FUN_468e00, ())
KEEP_METHOD(void, Obj_48c450, FUN_48c450, ())

struct Obj_4023e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual char v20();
    char b4;
    char b5;
    char pad6[0x46];
    int a4c;
    int a50;
    char pad54[0x5c];
    int data[16];

    bool FUN_4023e0();
};

bool Obj_4023e0::FUN_4023e0()
{
    if (!b5)
    {
        a50 = a4c;
        a4c = 0;
        memset(data, 0, sizeof(data));
        return false;
    }
    if (v20())
        return true;
    return false;
}

struct Entry_8a8d2c
{
    IntVec3 a;
    IntVec3 c;
    IntVec3 b;
    IntVec3 d;
    char rest[0x84 - 0x30];
};
extern Entry_8a8d2c g_8a8d2c[];

void FUN_418230(int i, const IntVec3 *a, const IntVec3 *b)
{
    g_8a8d2c[i].a = *a;
    g_8a8d2c[i].b = *b;
}

void FUN_418270(int i, const IntVec3 *c, const IntVec3 *d)
{
    g_8a8d2c[i].c = *c;
    g_8a8d2c[i].d = *d;
}

extern int g_7d39a0[];
int FUN_4503d0();
int FUN_456d10();
void FUN_450490(int);

void FUN_451140(int i, int v)
{
    if (i < 14)
    {
        g_7d39a0[i] = v;
        if (g_780258 == 4)
        {
            FUN_456d20(FUN_4503d0());
            FUN_450490(FUN_456d10());
        }
    }
}

// NONMATCHING: register allocation of the colour bytes.
void FUN_451840(int i, unsigned char r, unsigned char g, unsigned char b)
{
    Entry_7d3a10 *e = &g_7d3a10_entries[i];
    e->r = r;
    e->g = g;
    e->color = r << 16 | g << 8 | b;
    e->b = b;
}

KEEP_METHOD(bool, Obj_4023e0, FUN_4023e0, ())
KEEP_FUNCTION(FUN_451140)
KEEP_FUNCTION(FUN_451840)

extern unsigned int g_6546c0[];

bool FUN_487940(unsigned int v)
{
    int lo = -1;
    int hi = 0x22;
    int mid;
    do
    {
        mid = (hi + lo) >> 1;
        if (v <= g_6546c0[mid])
            hi = mid;
        else
            lo = mid;
    } while (hi - lo > 1);
    if (v == g_6546c0[mid])
        return true;
    return false;
}

struct Node_48da20
{
    char pad[0x10];
    Obj_465250 s10;
    char pad11[0x9f];
    Obj_465250 sb0;
    char padb1[0x52b];
    Node_48da20 *next;

    ~Node_48da20();
};

struct List_48e490
{
    int pad[2];
    Node_48da20 *head;

    void FUN_48e490();
    void FUN_48e440();
};

void List_48e490::FUN_48e490()
{
    Node_48da20 *n = head;
    while (n)
    {
        Node_48da20 *cur = n;
        n = n->next;
        delete cur;
    }
    head = 0;
}

struct Node_4ed020
{
    char pad[8];
    int ready;
    int active;
    char pad10[4];
    Obj_465250 sub;
    char pad15[0x15f];
    Node_4ed020 *next;

    ~Node_4ed020();
};

struct List_4edab0
{
    int pad[2];
    Node_4ed020 *head;

    void FUN_4edab0();
};

void List_4edab0::FUN_4edab0()
{
    Node_4ed020 *n = head;
    while (n)
    {
        Node_4ed020 *cur = n;
        n = n->next;
        delete cur;
    }
    head = 0;
}

struct Writer_491900
{
    int pad;
    char *data;
    int size;
    int pad2;
    int pos;
    char pad14[2];
    char dirty;

    void FUN_491900(const char *src, int count);
    void FUN_491940(const char *src, int count);
};

// NONMATCHING: the EXE loads src before saving esi (same as FUN_491860).
void Writer_491900::FUN_491900(const char *src, int count)
{
    while (count)
    {
        data[pos] = *src;
        pos++;
        src++;
        count--;
    }
    if (pos > size)
        size = pos;
}

int FUN_43fa90();
char FUN_43f9c0();

void FUN_49d460()
{
    if (FUN_43fa90())
        FUN_43f8c0(0x10);
    if (FUN_43f980())
        FUN_43f990(0x1d);
    if (!FUN_43f9c0())
        g_8367bc--;
}

// NONMATCHING: register allocation (mask in ebx, counter in edi).
unsigned short FUN_4b89e0()
{
    int mask = 0;
    unsigned short n = FUN_456d60();
    for (unsigned short i = 0; i < n; i++)
        mask |= 1 << FUN_455b00(i);
    return mask;
}

struct Session_90
{
    char pad[0x90];
    int limit;
};
extern Session_90 *g_7d68ac_90;

struct Obj_4f4b90
{
    char pad[0x254];
    int a254;
    char pad2[0x28c - 0x258];
    int a28c;
    char pad3[0x2a0 - 0x290];
    int a2a0;
    char pad4[0x858 - 0x2a4];
    int a858;

    bool FUN_4f4b90();
};

bool Obj_4f4b90::FUN_4f4b90()
{
    if (a2a0)
        return true;
    if (a254 > g_7d68ac_90->limit)
        return true;
    if (a28c > 7 && a858)
        return true;
    return false;
}

KEEP_METHOD(void, List_48e490, FUN_48e490, ())
KEEP_METHOD(void, List_4edab0, FUN_4edab0, ())
KEEP_METHOD(void, Writer_491900, FUN_491900, (const char *, int))
KEEP_METHOD(bool, Obj_4f4b90, FUN_4f4b90, ())

int FUN_411b20(Releasable *o);

struct Obj_507200
{
    char pad[0x7c];
    Releasable *a7c;
    Releasable *a80;

    void FUN_507200();
};

void Obj_507200::FUN_507200()
{
    FUN_49a650();
    if (a80)
        a80->Release();
    if (a7c)
        FUN_411b20(a7c);
    a80 = 0;
    a7c = 0;
}

struct Buffer_515660
{
    const char *data;
    unsigned int size;
};
extern int g_63aa7c;
extern int g_63aa84;
extern char *g_63aa78;

bool FUN_515660(Buffer_515660 *b)
{
    g_63aa7c = b->size;
    g_63aa84 = 0;
    memcpy(g_63aa78, b->data, b->size);
    return true;
}

int FUN_423e30(int, int);

void FUN_423df0(int w, int v)
{
    if (v != (int)0x80000000 && !FUN_423e30(w, v))
    {
        do
            ResumeThread(g_955a5c);
        while (!FUN_423e30(w, v));
    }
}

extern int g_98abdc;

struct Global_659930b
{
    int FUN_56ee70();
};
extern Global_659930b g_659930_b;

struct Obj_4305b0
{
    int pad;
    Inner_48f8e0 inner;

    void FUN_4305b0();
};

void Obj_4305b0::FUN_4305b0()
{
    if (g_98abdc++ > 0x3c)
    {
        if (g_659930_b.FUN_56ee70() == 2)
            inner.FUN_48f8e0();
        g_98abdc = 0;
    }
}

extern int g_7d28b0[6];
extern int g_7d28c8;
void FUN_4518e0();
void FUN_407940();

void FUN_449fc0()
{
    FUN_4518e0();
    FUN_407940();
    g_7d28b0[0] = 1;
    g_7d28b0[1] = 1;
    g_7d28b0[2] = 1;
    g_7d28b0[3] = 1;
    g_7d28b0[4] = 1;
    g_7d28b0[5] = 1;
    g_7d28c8 = 3;
}

KEEP_METHOD(void, Obj_507200, FUN_507200, ())
KEEP_FUNCTION(FUN_515660)
KEEP_METHOD(void, Obj_4305b0, FUN_4305b0, ())

struct Entry_7f2548
{
    char pad[0x34];
    int amount;
    char rest[0x44 - 0x38];
};
extern Entry_7f2548 g_7f2548[];
extern int g_7f23c4;

struct Obj_799d18
{
    char pad[0x68];
    int a68;
};
extern Obj_799d18 *g_799d18_o;

// NONMATCHING: register choice for the pushed index.
void FUN_45afb0(int amount)
{
    Entry_7f2548 *e = &g_7f2548[FUN_44c940(g_799d18_o->a68)];
    e->amount -= amount;
    g_7f23c4 += amount * -10000;
}

struct List_64e090
{
    signed char *items;
    int count;
};
extern List_64e090 g_64e090[];

struct Obj_477290
{
    char pad[0x24];
    int list;
};

void FUN_477290(char *out, const Obj_477290 *o)
{
    if (o)
    {
        List_64e090 *l = &g_64e090[o->list];
        for (int i = 0; i < l->count; i++)
            out[l->items[i]] = 1;
    }
}

extern char g_80fb09;
extern char g_80fb18;
void FUN_47ca40();
void FUN_47c8a0();

void FUN_47cf00()
{
    if (g_78026c == 16 && FUN_49b2d0() < 60)
        g_80fb09 = 1;
    if (g_804388 <= 0 && g_80fb18)
        FUN_47ca40();
    else
        FUN_47c8a0();
}

struct Text_48ee80
{
    char pad[0x4e];
    char text[0x40a];
    int length;
};

void FUN_48ee80(Text_48ee80 *t, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    _vsnprintf(t->text, 0x400, format, args);
    t->length = strlen(format);
}

struct Rec_4b5630
{
    int a;
    int b;
    int c;
    int d;
};

struct Reloc_4b5630
{
    int key;
    Rec_4b5630 *rec;
};

struct Base_4b5630
{
    char pad[0x60];
    int base;
};

void FUN_4b5630(Reloc_4b5630 *e, const Base_4b5630 *o)
{
    if (e->key != -1)
    {
        do
        {
            Rec_4b5630 *r = e->rec = (Rec_4b5630 *)((char *)e->rec + o->base);
            if (r->a)
                r->b += o->base;
            if (r->c)
                r->d += o->base;
            e++;
        } while (e->key != -1);
    }
}

extern int g_84284c_count;
extern signed char g_842884;
extern int g_842880;

void FUN_4b6ee0(signed char v)
{
    g_842884 = v;
    if (v >= g_84284c_count)
    {
        g_842884 = 0;
        g_842880 = 0;
        return;
    }
    if (v < 0)
        g_842884 = 0;
    g_842880 = 0;
}

struct Inner_446830
{
    void FUN_446830();
};

struct Obj_4d4140
{
    char pad[0x37c];
    int a37c;
    Inner_48e440 a;
    char pad2[0x9d8 - 0x381];
    Inner_446830 b;

    void FUN_4d4140();
    void FUN_4d3ee0(int);
};

void Obj_4d4140::FUN_4d4140()
{
    FUN_401030(0);
    a.FUN_48e440();
    b.FUN_446830();
    FUN_4d3ee0(0x1e);
    a37c = 0;
}

struct Obj_4dfe40
{
    char pad[0x1b48];
    char name[16];

    int FUN_4dfe40();
};

int Obj_4dfe40::FUN_4dfe40()
{
    if (strlen(name) < 6)
        return 1;
    return strrchr(name, ' ') ? 2 : 0;
}

KEEP_FUNCTION(FUN_477290)
KEEP_FUNCTION(FUN_48ee80)
KEEP_FUNCTION(FUN_4b6ee0)
KEEP_METHOD(void, Obj_4d4140, FUN_4d4140, ())
KEEP_METHOD(int, Obj_4dfe40, FUN_4dfe40, ())

struct Obj_8a8c7c
{
    char pad[0x130];
    char *data;
    int size;
};
extern Obj_8a8c7c *g_8a8c7c;
extern int g_8a8c78;

// NONMATCHING: the EXE keeps &o->data in esi and o in edi.
bool FUN_416830()
{
    Obj_8a8c7c *o = g_8a8c7c;
    delete[] o->data;
    o->size = 0;
    o->data = 0;
    g_8a8c78 = -1;
    return true;
}

extern char **g_956bec;
extern unsigned int g_956bf0;
extern int g_956c00[21];
extern int g_956bf4;
extern int g_95b220;

void FUN_42cfa0()
{
    memset(*g_956bec, 0, g_956bf0);
    memset(g_956c00, 0, sizeof(g_956c00));
    g_956bf4 = 0;
    g_95b220 = 0;
}

// NONMATCHING: register allocation.
int FUN_432360(char *buffer, int size, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int length = _vscprintf(format, args);
    _vsnprintf(buffer, size, format, args);
    buffer[size - 1] = 0;
    return length;
}

struct RefObj
{
    virtual void Delete(int);
    int refs;
    char pad[0x5c];
    char *a64;
    char *a68;
};

struct Holder_8c
{
    char pad[0x2c];
    RefObj *obj;

    void FUN_526c20();
};

struct Holder_98a6fc
{
    char pad[0x8c];
    Holder_8c *h;
};
extern Holder_98a6fc *g_98a6fc;

struct Target_438860
{
    char pad[0x28];
    char b28;
    char pad2[0x33];
    int a5c;
};

void FUN_438860(Target_438860 *t)
{
    RefObj *o = g_98a6fc->h->obj;
    if (o)
        o->refs++;
    *o->a64 = 0;
    *o->a68 = 0;
    t->b28 = 1;
    t->a5c = 0;
    if (--o->refs == 0)
        o->Delete(1);
}

struct Entry48
{
    int a0;
    int pad[3];
    int a10;
    int a14;
    int pad2[6];
    int a30;
    int a34;
    int a38;
    int pad3[3];
};
extern Entry48 g_7c2800_e[0x223];

void FUN_4487d0()
{
    memset(g_7c2800_e, 0, 0x2676 * 4);
    Entry48 *e = g_7c2800_e;
    for (int n = 0x223; n; n--, e++)
    {
        e->a0 = 0;
        e->a10 = 0;
        e->a14 = 7;
        e->a38 = 0;
        e->a34 = 0;
    }
}


int FUN_44bdd0();
int FUN_44be00();

struct Obj_458410
{
    int a0;
    int pad[2];
    int ac;
};

int FUN_458410(const Obj_458410 *o)
{
    if (o->a0 == 0)
        return o->ac == FUN_44bdd0();
    return o->ac == FUN_450560(FUN_44be00());
}

KEEP_FUNCTION(FUN_432360)
KEEP_FUNCTION(FUN_458410)
KEEP_FUNCTION(FUN_44c8d0)

int FUN_4532e0();
void FUN_440d90();

void FUN_48b0b0()
{
    if (FUN_43f8f0() == 12)
    {
        if (FUN_4532e0() == 2)
            FUN_43f8c0(5);
        else
            FUN_43f8c0(10);
        return;
    }
    FUN_43f8c0(13);
    FUN_440d90();
}

struct FVec4
{
    float x, y, z, w;
};
extern FVec4 g_680ae8[];
int FUN_44c2c0();

void FUN_49f3a0(float *v, int apply)
{
    int k = FUN_44c2c0();
    if (apply)
    {
        v[0] += g_680ae8[k].x;
        v[1] += g_680ae8[k].y;
    }
}

extern float g_842838;
extern float g_842848;
extern int g_842858;

void FUN_4b7140()
{
    g_842838 += g_842848;
    g_842858++;
    if (g_842838 >= 0.99f)
        g_842838 = 0.99f;
}

struct Obj_4c7360
{
    char pad[0x56c];
    int sel56c;
    char b570;
    char pad571[0x523];
    Item_a0 a[6];
    Item_a0 b[6];
    Item_a0 c[6];
    char pad15d4[0x4b0];
    int sel1a84;

    void FUN_4c7360();
    void FUN_4c7b20(int, int);
    void FUN_4c8880(int, int);
    void FUN_4c7f30();
    void FUN_4c8c80();
};

void Obj_4c7360::FUN_4c7360()
{
    for (int i = 0; i < 6; i++)
    {
        a[i].inner.FUN_465250();
        b[i].inner.FUN_465250();
        c[i].inner.FUN_465250();
    }
}

struct Inner_4c5440
{
    void FUN_4c5440();
};

struct Obj_4d63f0
{
    char pad[0x34];
    Inner_48e440 a;
    char pad2[0x7fc - 0x35];
    Inner_4c5440 b;
    char pad3[0x8bc - 0x7fd];
    Inner_4c5440 c;
    char pad4[0x9b8 - 0x8bd];
    char b9b8;
    char pad5[3];
    VirtualInner d;

    void FUN_4d63f0();
};

void Obj_4d63f0::FUN_4d63f0()
{
    a.FUN_48e440();
    b.FUN_4c5440();
    c.FUN_4c5440();
    d.v4();
    b9b8 = 1;
}

struct Obj_4edc80
{
    int a[9];
    int data[25];
    int a88;

    void FUN_4edc80();
};

void Obj_4edc80::FUN_4edc80()
{
    a[0] = 0;
    a[1] = 0;
    a[2] = 0;
    a[3] = 0;
    a[4] = 0;
    a[5] = 0x280;
    a[6] = 0;
    a[7] = 0;
    a[8] = 0;
    memset(data, 0, sizeof(data));
    a88 = -1;
}

struct Entry_84d978
{
    int a;
    int b;
    int c;
    int d;
};
extern Entry_84d978 g_84d978[];

void FUN_4f2020(int i, int v)
{
    if (g_84d978[i].b == 2)
    {
        g_84d978[i].a = 0;
        g_84d978[i].b = 0;
        g_84d978[i].c = 0;
        g_84d978[i].d = v;
        g_84de64 = 1;
    }
}

struct IDirect3DTexture9_min
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual long __stdcall GetSurfaceLevel(unsigned int, void **);
};
extern "C" long __stdcall D3DXCreateTexture(void *, unsigned int, unsigned int, unsigned int, unsigned long, int, int, IDirect3DTexture9_min **);
extern void *g_89bd60_dev;

struct Obj_507180
{
    char pad[0x7c];
    IDirect3DTexture9_min *texture;
    void *surface;

    void FUN_507180();
};

void Obj_507180::FUN_507180()
{
    D3DXCreateTexture(g_89bd60_dev, 0x100, 0x100, 1, 1, 0x15, 0, &texture);
    texture->GetSurfaceLevel(0, &surface);
}

KEEP_FUNCTION(FUN_49f3a0)
KEEP_METHOD(void, Obj_4c7360, FUN_4c7360, ())
KEEP_METHOD(void, Obj_4d63f0, FUN_4d63f0, ())
KEEP_METHOD(void, Obj_4edc80, FUN_4edc80, ())
KEEP_FUNCTION(FUN_4f2020)
KEEP_METHOD(void, Obj_507180, FUN_507180, ())

struct Obj_508ac0
{
    int pad[3];
    int ac;
    int a10;
    float f14;
    int a18;
    float f1c;
    float f20;
    int a24;
    int a28;
    int a2c;
    int a30;
    int a34;

    void FUN_508ac0();
};

void Obj_508ac0::FUN_508ac0()
{
    FUN_49a650();
    ac = 0;
    f14 = 0.0f;
    a10 = 0;
    a18 = 0;
    f20 = 0.0f;
    f1c = 0.0f;
    a24 = -1;
    a28 = -1;
    a2c = -1;
    a30 = 0;
    a34 = -1;
}

struct Counter_512000
{
    int pad[3];
    int a;
    int b;

    void FUN_512000();
};

void Counter_512000::FUN_512000()
{
    a = 0;
    b = 0;
    for (int i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].type == 2)
            a++;
        else if (g_85b368[i].type == 3)
            b++;
    }
}

extern char g_98a654;

struct Obj_438510
{
    int pad;
    Inner_48f8e0 inner;
    char pad2[0x5c - 0x10];
    int count;

    void FUN_438510();
};

void Obj_438510::FUN_438510()
{
    if (++count > 0x3c)
    {
        if (!g_98a654 && g_659930_b.FUN_56ee70() == 2)
            inner.FUN_48f8e0();
        count = 0;
    }
}

struct Obj_7d3188d
{
    char pad[0x2c];
    int a2c;
    int a30;
};
extern Obj_7d3188d *g_7d3188_d;

bool FUN_44b7b0(int v)
{
    if (g_7d33d0 && v == 0)
        return true;
    Obj_7d3188d *o = g_7d3188_d;
    if (o->a2c == -1 && o->a30 == -1 && v == 0)
    {
        g_7d33d0 = 1;
        return true;
    }
    return false;
}

struct Global_988dc8c
{
    void FUN_430630();
    void FUN_4306d0(int);
    void FUN_4306a0();
};
extern Global_988dc8c g_988dc8_c;
void FUN_435ae0(int);

void FUN_454140(int mode, int arg)
{
    switch (mode)
    {
    case 0:
        g_988dc8_c.FUN_430630();
        g_988dc8_c.FUN_4306d0(0);
        g_988dc8_c.FUN_4306a0();
        break;
    case 1:
        FUN_435ae0(arg);
        break;
    }
}

extern short g_7f8acc;
extern short g_7f8ace;
extern short g_7f8aca;
extern short g_7f8ac8;
extern char g_7f8ad2;
extern int g_7f8ac4;
extern int g_7f8ac0;
extern int g_7f1978;
extern int g_7f8afc;
extern int g_7f1c3c;

void FUN_45d0a0(short a, short b)
{
    g_7f8acc = a;
    g_7f8ace = b;
    g_7f8aca = 0;
    g_7f8ac8 = 0;
    g_7f8ad2 = 0;
    g_7f8ac4 = 0;
    g_7f8ac0 = 0;
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f1c3c = 0;
}

struct Obj_468710
{
    char pad[0x5f4];
    char text[0x102];
    short length;

    void FUN_468710(const char *s);
};

void Obj_468710::FUN_468710(const char *s)
{
    text[0] = 0;
    strncpy(text, s, 0x100);
    length = strlen(text);
}

KEEP_METHOD(void, Obj_508ac0, FUN_508ac0, ())
KEEP_METHOD(void, Counter_512000, FUN_512000, ())
KEEP_METHOD(void, Obj_438510, FUN_438510, ())
KEEP_FUNCTION(FUN_44b7b0)
KEEP_FUNCTION(FUN_454140)
KEEP_METHOD(void, Obj_468710, FUN_468710, (const char *))

struct Chain_314
{
    char pad[0x314];
    Chain_314 *next;
};
extern Chain_314 *g_799d18_chain;
extern Chain_314 *g_803750[];

void FUN_46e460()
{
    Chain_314 *p = g_799d18_chain->next;
    int i = 0;
    while (p)
    {
        g_803750[i] = p;
        p = p->next;
        i++;
    }
    g_803750[i] = 0;
}

struct Pos_83637c
{
    int row;
    int col;
};
extern Pos_83637c *g_83637c_pos;
extern unsigned char g_7c25b7[][5];
extern unsigned char g_7c25bc[][5];
extern int g_67e6b0;
extern unsigned char g_7c27d4;

// NONMATCHING: the EXE recomputes the cell address for the store.
void FUN_495a20()
{
    int row = g_83637c_pos->row;
    int col = g_83637c_pos->col;
    int v = g_7c25b7[row][col];
    if (g_67e6b0 > v || v == 7)
    {
        g_7c27d4 |= 2;
        g_7c25bc[row - 1][col] = g_67e6b0;
    }
}

struct Obj_4a47f0
{
    char pad[0xdec];
    int value;
};

// NONMATCHING: register allocation (value in ecx, object in eax).
void FUN_4a47f0(Obj_4a47f0 *o, int mode)
{
    int v;
    if (mode < 0)
        return;
    if (mode > 1)
    {
        if (mode != 2)
            return;
        v = 0x78;
    }
    else
    {
        if (FUN_456d60() <= 1)
            return;
        v = 0xb4;
    }
    if (o->value < v)
        o->value = v;
}

void FUN_424940(int);

struct Obj_4fdf20
{
    char pad[0x760c];
    float f760c;

    void FUN_4fdf20();
};

void Obj_4fdf20::FUN_4fdf20()
{
    f760c = 4.0f;
    FUN_428460(0x2c00b2, 6, 3, 0, 0xf0);
    FUN_424940(0x4d);
    FUN_424940(0x16c);
}

struct Rec20
{
    int id;
    char rest[0x1c];
};

struct Lists_58
{
    char pad[0x70];
    Rec20 *list70;
    Rec20 *list74;
    Rec20 *list78;
    Rec20 *list7c;
};

struct Owner_58
{
    short id;
    char pad[0x56];
    Lists_58 *lists;
};

struct Obj_50afb0
{
    void FUN_521a20(Rec20 *, Owner_58 *);
    void FUN_50afb0(Owner_58 *o);
    void FUN_50ee20(Owner_58 *o);
    void FUN_510fc0(Owner_58 *o);
    void FUN_511b50(Owner_58 *o);
    void FUN_510f70(Owner_58 *o);
    void FUN_50edd0(Owner_58 *o);
    void FUN_511b00(Owner_58 *o);
    void FUN_5219b0(struct Rec2c *, int);
};

void Obj_50afb0::FUN_50afb0(Owner_58 *o)
{
    Lists_58 *l = o->lists;
    for (int i = 0; l->list78; i++)
    {
        if (l->list78[i].id == -1)
            break;
        FUN_521a20(&l->list78[i], o);
    }
}

void Obj_50afb0::FUN_50ee20(Owner_58 *o)
{
    Lists_58 *l = o->lists;
    for (int i = 0; l->list70; i++)
    {
        if (l->list70[i].id == -1)
            break;
        FUN_521a20(&l->list70[i], o);
    }
}

void FUN_40a270(void *);
void FUN_40eff0(D3DXVECTOR3 *, void *, int);

struct Obj_517730
{
    char pad[0x10];
    D3DXMATRIX m;
    int a50[3];
    int a5c;
};

void FUN_517730(Obj_517730 *o, int a, D3DXVECTOR3 *v)
{
    FUN_409f90(&o->m);
    FUN_40a270(&o->a5c);
    FUN_40eff0(v, o->a50, a);
    FUN_40a7d0(v, v);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4a47f0)
KEEP_METHOD(void, Obj_4fdf20, FUN_4fdf20, ())
KEEP_METHOD(void, Obj_50afb0, FUN_50afb0, (Owner_58 *))
KEEP_METHOD(void, Obj_50afb0, FUN_50ee20, (Owner_58 *))
KEEP_FUNCTION(FUN_517730)

extern int g_957b04;
extern void *g_957a6c_p[];
extern void *g_957a8c;

void FUN_42e060()
{
    for (int i = 0; i < g_957b04; i++)
        free(g_957a6c_p[i]);
    free(g_957a8c);
}

struct Src_439270
{
    char pad[0x14];
    char name[0x11];
    char code[8];
};
extern char g_7c205c[][16];
extern char g_7c20dc[][8];
extern int g_98ab18;

// NONMATCHING: the EXE keeps two pointers and reloads the row index (aliasing).
void FUN_439270(const Src_439270 *s)
{
    char *d = g_7c205c[g_98ab18];
    const char *p = s->name;
    while ((*d++ = *p++) != 0)
        ;
    d = g_7c20dc[g_98ab18];
    p = s->code;
    while ((*d++ = *p++) != 0)
        ;
}

struct Pair8
{
    int value;
    int key;
};

struct Obj_4461e0
{
    Pair8 *items;
    int count;
    int current;

    bool FUN_4461e0(int key);
};

bool Obj_4461e0::FUN_4461e0(int key)
{
    for (int i = 0; i < count; i++)
    {
        if (items[i].key == key)
        {
            current = i;
            return true;
        }
    }
    current = 0;
    return false;
}

struct Node_453c60
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    int pad[3];
    Node_453c60 *next;
};
extern Node_453c60 g_830bec;
extern int g_7d68b4;

struct Obj_453c60
{
    int pad;
    char b4;
    char b5;
    char pad6[6];
    Node_453c60 *head;

    void FUN_453c40();
    void FUN_453c60();
    int *FUN_453cd0();
    int *FUN_435ec0();
    void FUN_453d50();
};

void Obj_453c60::FUN_453c60()
{
    for (Node_453c60 *n = head; n; n = n->next)
    {
        if (n != &g_830bec || b5)
            n->v2();
    }
    g_7d68b4++;
}

extern float g_5b3df0[];

float FUN_46cd60()
{
    extern float g_62806c;
    float r = g_62806c;
    if (g_780258 == 3 || g_780258 == 4)
    {
        signed char n = FUN_456d60();
        if (n > 1)
            r = g_5b3df0[n];
    }
    return r;
}

KEEP_METHOD(bool, Obj_4461e0, FUN_4461e0, (int))
KEEP_METHOD(void, Obj_453c60, FUN_453c60, ())

extern char g_830c00;

struct Obj_492a00
{
    char pad[0x1321];
    char b1321;

    int FUN_492a00();
};

int Obj_492a00::FUN_492a00()
{
    if (g_780258 == 3 || g_780258 == 4 || b1321)
    {
        if (g_830c00 || FUN_4035f0()->FUN_441260())
            return 0;
    }
    return 5;
}

void FUN_49c840();

void FUN_49c980()
{
    int r = FUN_4035f0()->FUN_440dc0();
    if (r != -1)
        FUN_43f8c0(r);
    if (g_780258 == 4)
        FUN_49c840();
    FUN_42cc00(0x1e0, 0x168);
}

extern void *g_850b1c;
extern int g_850b0c;
extern char g_850b05;
extern char g_850b2c;
extern int g_850b18;

struct Entry32
{
    char bytes[32];
};

int FUN_4f52e0(int count)
{
    g_850b1c = new Entry32[count];
    g_850b0c = 0;
    g_850b04 = 0;
    g_850b05 = 0;
    g_850b2c = 0;
    g_850b10 = 0;
    g_850b18 = 1;
    return 1;
}

KEEP_METHOD(int, Obj_492a00, FUN_492a00, ())
KEEP_FUNCTION(FUN_4f52e0)

struct Obj_413200
{
    int pad;
    int a4;
    char pad8[0x7c];
    int a84;
    int a88;
    int a8c;
    int a90;

    long FUN_413200(int a, int b, int c, int d);
};

long Obj_413200::FUN_413200(int a, int b, int c, int d)
{
    a4 = c;
    a88 = a;
    a8c = a;
    a90 = b;
    a84 = 1;
    return d == 1 ? 0 : 0x80004001L;
}

void __stdcall FUN_437a00(RefObj **objs, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
    {
        RefObj *o = objs[i];
        if (o && --o->refs == 0)
        {
            if (objs[i])
                objs[i]->Delete(1);
            objs[i] = 0;
        }
    }
}

void FUN_416aa0();

struct Obj_4695c0
{
    int pad;
    unsigned int flags;
    char pad8[0xa8];
    D3DXMATRIX m;
    char pad2[0x2c8 - 0xf0];
    float f2c8;
};

void FUN_4695c0(Obj_4695c0 *o)
{
    if (!(o->f2c8 > 0.0f) && (o->flags & 0x100) && (o->flags & 0x800))
    {
        FUN_409f90(&o->m);
        FUN_416aa0();
        FUN_40a010();
    }
}

struct Tag_47f1a0
{
    int magic;
    char pad[0x20];
    short w24;
    char pad2[0xc];
    char b32;
};

struct Entry_80fb48
{
    char pad[0x90];
    Tag_47f1a0 *tag;
    int f94;
    int value;
    int pad9c;
    int fa0;
};
extern Entry_80fb48 g_80fb48[];
extern int g_81043c;

int FUN_47f1a0(int i)
{
    Entry_80fb48 *e = &g_80fb48[i];
    int r = g_81043c;
    Tag_47f1a0 *t = e->tag;
    if (t && t->magic == 0x544f4851 && t->w24 == 0x132 && t->b32 == 1)
        r = e->value;
    return r;
}

struct Bytes_490f10
{
    char b[15];

    Bytes_490f10(int);
};

// NONMATCHING: the EXE reloads b[3] before adding 2 (and needs the standard thiscall).
Bytes_490f10::Bytes_490f10(int)
{
    b[0] = 0;
    b[1] = 0;
    b[8] = 0;
    b[4] = 0;
    b[5] = 1;
    b[12] = 1;
    b[2] = 0;
    b[9] = 0;
    b[10] = 1;
    b[3] = 4;
    b[13] = b[3] + 2;
    b[6] = 0;
    b[7] = 0;
    b[11] = 0;
    b[14] = 0;
}

extern int g_836350;
extern char *g_836354;
extern int g_836384;

void FUN_4964d0()
{
    g_836374 = 1;
    g_836350 = 0;
    delete[] g_836354;
    g_836354 = 0;
    g_836384 = 0;
    g_83637c = 0;
    g_836358 = 1;
}

struct Obj_499960
{
    char pad[0x120];
    unsigned char bits[0x2d4];
    unsigned char flags;

    void FUN_499960(int bit);
};

// NONMATCHING: the EXE updates the flag byte through al.
void Obj_499960::FUN_499960(int bit)
{
    flags |= 2;
    bits[bit / 8] |= 1 << bit % 8;
}

KEEP_METHOD(long, Obj_413200, FUN_413200, (int, int, int, int))
KEEP_FUNCTION(FUN_437a00)
KEEP_FUNCTION(FUN_4695c0)
KEEP_FUNCTION(FUN_47f1a0)
KEEP_METHOD(void, Obj_499960, FUN_499960, (int))

extern float g_7c2404;

int FUN_4ef4d0(int);

struct Entry1c_4d43f0
{
    char flag;
    char pad[7];
    int index;
    int pad2;
    char result;
    char rest[0xb];
};

struct Obj_4d43f0
{
    char pad[0x34];
    Entry1c_4d43f0 entries[30];

    void FUN_4d43f0();
};

void Obj_4d43f0::FUN_4d43f0()
{
    int t = (int)g_7c2404;
    for (int i = 0; i < 30; i++)
    {
        if (entries[i].flag)
            entries[i].result = 1;
        else
            entries[i].result = t >= FUN_4ef4d0(entries[i].index);
    }
}

struct Inner_4659f0b
{
    void FUN_4659f0();
};

struct Obj_4dd890
{
    char pad[0x4c];
    Inner_4659f0b a;
    char pad2[0xec - 0x4d];
    Inner_4659f0b c;
    char pad3[0x18c - 0xed];
    Inner_4659f0b b;
    char pad4[0x22c - 0x18d];
    Inner_4659f0b d;
    char pad5[0x5ec - 0x22d];
    VirtualInner e;

    void FUN_4dd890();
};

void Obj_4dd890::FUN_4dd890()
{
    a.FUN_4659f0();
    b.FUN_4659f0();
    c.FUN_4659f0();
    d.FUN_4659f0();
    e.v3();
}

struct Obj_431380
{
    char pad[0x14];
    Obj_525f80 *a14;
    Obj_525f80 *a18;
    int a1c;
    int a20;
    char b24;

    void FUN_431380();
    void FUN_48f900();
};

void Obj_431380::FUN_431380()
{
    if (b24)
        b24 = 0;
    if (a14)
    {
        a14->FUN_525f80();
        a14 = 0;
    }
    if (a18)
    {
        a18->FUN_525f80();
        a18 = 0;
    }
    a20 = 0;
    a1c = 0;
    FUN_48f900();
}

struct Item_564c90
{
    int FUN_564c90();
};

struct Obj_444840
{
    char pad[0x280];
    Item_564c90 *items[0x81];
    int index;
    char pad2[0xcf4 - 0x488];
    Inner_4659f0b a;
    char pad3[7];
    int acfc;
    char pad4[0xd94 - 0xd00];
    char bd94;

    void FUN_444840();
    void FUN_4447d0(int);
};

void Obj_444840::FUN_444840()
{
    a.FUN_4659f0();
    if (acfc == -1 && bd94)
        FUN_4447d0(items[index]->FUN_564c90());
}

KEEP_METHOD(void, Obj_4d43f0, FUN_4d43f0, ())
KEEP_METHOD(void, Obj_4dd890, FUN_4dd890, ())
KEEP_METHOD(void, Obj_431380, FUN_431380, ())
KEEP_METHOD(void, Obj_444840, FUN_444840, ())

struct Item_481500
{
    int pad[2];
    int state;
    char pad2[0x4c];
    int *kind;
};

struct Obj_481500
{
    char pad[0x80];
    Item_481500 *item;

    void FUN_481500();
};

void Obj_481500::FUN_481500()
{
    Item_481500 *i = item;
    if (i && i->kind && i->state == 4)
    {
        switch (*i->kind)
        {
        case 0x15:
            FUN_424940(0x9d8);
            break;
        case 0x17:
            FUN_424940(0x9e1);
            break;
        }
    }
}

void FUN_4999d0();

void FUN_48b070()
{
    FUN_428600();
    if (FUN_43f8e0() == 0x20)
        FUN_4999d0();
    FUN_440330(4, 1);
    FUN_4401d0(2);
    FUN_4299c0(0x2e);
    FUN_42dfb0(0x2e);
    FUN_42dfb0(0x12);
}

struct Queue16
{
    int a;
    int pad;
    int b;
    char c;
    char d;
    char pad2[2];
};
extern signed char g_841fa8_n;
extern Queue16 g_841fb0[];
extern signed char g_841ff0_n;
extern Queue16 g_841ff8[];

void FUN_4acfc0(int a, char c, int b, char d)
{
    signed char n = g_841fa8_n;
    g_841fb0[n].a = a;
    g_841fb0[n].c = c;
    g_841fb0[n].b = b;
    g_841fb0[n].d = d;
    g_841fa8_n = n + 1;
}

void FUN_4ad1a0(int a, char c, int b, char d)
{
    signed char n = g_841ff0_n;
    g_841ff8[n].a = a;
    g_841ff8[n].c = c;
    g_841ff8[n].b = b;
    g_841ff8[n].d = d;
    g_841ff0_n = n + 1;
}

extern char *g_84a208;

int FUN_4bf370(char mode, int target)
{
    int n = 0;
    if (target == 4 && (mode == 4 || mode == 6 || mode == 8 || mode == 9))
        target = 5;
    int *p = (int *)(g_84a208 + 8);
    do
    {
        p += 3;
        n++;
    } while (*p != target);
    return n;
}

struct Singleton_51c
{
    char pad[0x51c];
    Inner_446fc0 inner;
};

Singleton_51c *FUN_4035f0_game();

struct Obj_4c7630
{
    char pad[0x1f14];
    VirtualInner panel;
    char pad2[0x31c4 - 0x1f18];
    char b31c4;

    void FUN_4c7630();
};

// NONMATCHING: instruction selection (lea for the member address in the EXE).
void Obj_4c7630::FUN_4c7630()
{
    if (b31c4)
    {
        b31c4 = 0;
        panel.v4();
        FUN_4035f0_game()->inner.FUN_4464f0();
        ((Obj_440e10 *)FUN_4035f0())->FUN_440e60();
    }
}

KEEP_METHOD(void, Obj_481500, FUN_481500, ())
KEEP_FUNCTION(FUN_4acfc0)
KEEP_FUNCTION(FUN_4ad1a0)
KEEP_METHOD(void, Obj_4c7630, FUN_4c7630, ())

float FUN_449330(float y, float x);
int __stdcall FUN_4493b0(float x);

int FUN_487750(float ax, float ay, float bx, float by)
{
    return FUN_4493b0(FUN_449330(ax - bx, ay - by) * 10430.378f);
}

KEEP_FUNCTION(FUN_487750)

struct Global_98a650
{
    void FUN_435d60();
};
extern Global_98a650 g_98a650_obj;

struct Global_98ab70
{
    void FUN_4390b0(int, char *, char *, int);
};
extern Global_98ab70 g_98ab70;

struct Obj_4df660
{
    char pad[0x34];
    int index;

    int FUN_4df660();
};

int Obj_4df660::FUN_4df660()
{
    g_98a650_obj.FUN_435d60();
    g_7d68d8 = 5;
    g_98ab70.FUN_4390b0(2, g_7c205c[index], g_7c20dc[index], 0);
    return 0;
}

struct Sub8i
{
    int v[8];

    void Clear()
    {
        v[0] = 0;
        v[1] = 0;
        v[2] = 0;
        v[3] = 0;
        v[4] = 0;
        v[5] = 0;
        v[6] = 0;
        v[7] = 0;
    }
};

struct Obj_4ff130
{
    float f0;
    int a4;
    float f8;
    float fc;
    int a10;
    int a14;
    Sub8i sub;
};

// NONMATCHING: EXE adds 0x18 to the base before the zero stores
void __stdcall FUN_4ff130(Obj_4ff130 *o, int)
{
    o->f0 = 0.0f;
    o->f8 = 0.0f;
    o->fc = 0.0f;
    o->a4 = 0;
    o->a10 = 0;
    o->a14 = 0;
    o->sub.Clear();
}

extern int g_5e5e98[][3];
void FUN_429780(unsigned int id, int *outA, int *outB);

struct Obj_50fd40
{
    char pad[0x20];
    int a20[3];
    int a2c[4];
    int count;
    int row;

    void FUN_50fd40();
};

void Obj_50fd40::FUN_50fd40()
{
    for (int i = 0; i < count; i++)
        FUN_429780(g_5e5e98[row][i], &a20[i], &a2c[i]);
}

struct Pair_7f8b00
{
    int a;
    int b;
};
extern Pair_7f8b00 g_7f8b00[3];
extern int g_7f2428;
void FUN_4bdaa0(void *, int, int);

void FUN_45b790()
{
    if (g_7f2428 == 14)
    {
        void *target = g_799d18;
        Pair_7f8b00 *p = g_7f8b00;
        for (int n = 3; n; n--, p++)
        {
            if (p->a)
                FUN_4bdaa0(target, p->a, p->b);
        }
    }
}

struct Course_477250
{
    char pad[0x54];
    int a54;
    int pad58;
    int a5c;
    char pad60[0x12];
    unsigned char b72;
    char rest[0xa0 - 0x73];
};
extern Course_477250 *g_80fb00_d;
extern int g_80fb04;

void FUN_477250(char *out)
{
    for (int i = 0; i < g_80fb04; i++)
    {
        Course_477250 *c = &g_80fb00_d[i];
        if (c->a54 && !c->a5c)
            out[c->b72] = 1;
    }
}

struct Widget_4deea0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    char FUN_48cbb0();
};

struct Obj_4deea0
{
    char pad[0x38];
    Inner_4ed3e0 a;
    char pad2[0x500 - 0x39];
    Widget_4deea0 w;
    char pad3[0x17b0 - 0x504];
    char b17b0;

    void FUN_4deea0();
};

void Obj_4deea0::FUN_4deea0()
{
    w.v2();
    w.v3();
    if (!b17b0 && w.FUN_48cbb0())
        a.FUN_4ed3e0();
}

KEEP_METHOD(int, Obj_4df660, FUN_4df660, ())
KEEP_FUNCTION(FUN_4ff130)
KEEP_METHOD(void, Obj_50fd40, FUN_50fd40, ())
KEEP_FUNCTION(FUN_477250)
KEEP_METHOD(void, Obj_4deea0, FUN_4deea0, ())

struct Obj_4e5d70
{
    char pad[0x34];
    VirtualInner panel;
    char pad2[0x12e4 - 0x38];
    char b12e4;
    char pad3[7];
    Item_a0 a[8];
    Item_a0 b[8];

    void FUN_4e5d70();
};

void Obj_4e5d70::FUN_4e5d70()
{
    for (int i = 0; i < 8; i++)
    {
        a[i].inner.FUN_465250();
        b[i].inner.FUN_465250();
    }
    b12e4 = 0;
    panel.v4();
}

void FUN_409ef0();
void FUN_40a170(const D3DXMATRIX *);
void FUN_519500(void *, void *);
void FUN_518fa0(void *, void *);
void FUN_519170(void *, void *);
void FUN_504ce0(void *, void *);

struct Obj_519830
{
    char pad[0x10];
    D3DXMATRIX m;
};

void FUN_519830(void *a, Obj_519830 *b)
{
    FUN_409ef0();
    FUN_40a170(&b->m);
    FUN_519500(a, b);
    FUN_518fa0(a, b);
    FUN_519170(a, b);
    FUN_504ce0(a, b);
    FUN_40a010();
}

struct Entry_89f690
{
    int a;
    int b;
    int pad[2];
    D3DXMATRIX m;
};
extern Entry_89f690 g_89f690[];
extern unsigned int g_89f66c;

inline void CopyMatrix(D3DXMATRIX *dst, const D3DXMATRIX *src)
{
    if (dst)
        *dst = *src;
}

void FUN_4113e0(int a, int b)
{
    unsigned int n = g_89f66c;
    if (n < 1)
    {
        Entry_89f690 *e = &g_89f690[n];
        e->a = a;
        e->b = b;
        CopyMatrix(&e->m, g_89b564);
        g_89f66c = n + 1;
    }
}

extern "C" __declspec(dllimport) int __stdcall BinkOpenDirectSound(unsigned long);
extern "C" __declspec(dllimport) int __stdcall BinkSetSoundSystem(void *, unsigned long);
extern unsigned long *g_74358c;
extern int g_95af30;

struct Caps9
{
    int pad[15];
    unsigned int textureCaps;
    int rest[60];
};

struct Device_caps
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual long __stdcall GetDeviceCaps(Caps9 *);
};
extern Device_caps *g_89bd60_caps;

void FUN_414940()
{
    Caps9 caps;
    BinkSetSoundSystem((void *)BinkOpenDirectSound, *g_74358c);
    g_89bd60_caps->GetDeviceCaps(&caps);
    g_95af30 = caps.textureCaps & 0x100;
}

KEEP_METHOD(void, Obj_4e5d70, FUN_4e5d70, ())
KEEP_FUNCTION(FUN_519830)

int FUN_423cf0(int, int, int, int, int *);

int FUN_423cb0(int a, int b, int c, int d)
{
    int result = 0;
    if (d)
        FUN_423df0(d, FUN_423cf0(a, b * c, 0, d, &result));
    return result;
}

extern char g_7d68bf;
extern char g_7d68bd;
void __stdcall FUN_435e20(void *);
void __stdcall FUN_453d20(int);

struct Obj_435e80
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    char b4;
    char b5;

    void FUN_435e80(char on);
};

void Obj_435e80::FUN_435e80(char on)
{
    if (on)
    {
        g_7d68bf = 1;
        b4 = 1;
        if (b5)
        {
            g_7d68bd = 0;
            v5();
        }
        else
        {
            g_7d68bd = 0;
            FUN_435e20(this);
        }
    }
    else
    {
        g_7d68bf = 0;
        FUN_453d20(0);
    }
}

extern unsigned short g_5a27d8[];

unsigned short FUN_449a80(const unsigned char *p, int n)
{
    unsigned short crc = 0xffff;
    for (int i = 0; i < n; i++)
        crc = (crc << 8) ^ g_5a27d8[(crc >> 8 ^ p[i]) & 0xff];
    return crc;
}

extern int g_7f1964;
extern int g_7f1958;
extern int g_7f195c;
extern int g_7f196c;

void FUN_45af40()
{
    if (g_7f1964)
    {
        FUN_440cd0(&g_7f1964);
        g_7f1958 = 0;
    }
    g_7f195c = 0;
    g_7f1960 = 2;
    g_7f196c = 15;
}

struct Item28
{
    char pad[0x1c];
    int index;
    char rest[8];
};
extern Item28 **g_84d6cc_items[];
extern int g_5da068[];
struct Base8
{
    int base;
    int pad;
};
extern Base8 g_5da050[];

void FUN_4f0d70(int a, int i)
{
    Item28 **p = g_84d6cc_items[i];
    Item28 *items = !p ? 0 : *p;
    FUN_440110(g_5da050[i].base + a, g_5da068[items[a].index]);
}

struct Rec2c
{
    int pad;
    int id;
    char rest[0x24];
};

struct Lists_7c
{
    char pad[0x7c];
    Rec2c *list;
};

struct Owner_7c
{
    short w0;
    char pad[0x56];
    Lists_7c *lists;
};

struct Obj_5114f0
{
    void FUN_5219b0(Rec2c *, int);
    void FUN_5114f0(Owner_7c *o);
};

void Obj_5114f0::FUN_5114f0(Owner_7c *o)
{
    Lists_7c *l = o->lists;
    for (int i = 0; l->list; i++)
    {
        if (l->list[i].id == -1)
            break;
        FUN_5219b0(&l->list[i], o->w0);
    }
}

KEEP_FUNCTION(FUN_423cb0)
KEEP_METHOD(void, Obj_435e80, FUN_435e80, (char))
KEEP_FUNCTION(FUN_449a80)
KEEP_FUNCTION(FUN_4f0d70)
KEEP_METHOD(void, Obj_5114f0, FUN_5114f0, (Owner_7c *))

struct Entry_9565b0
{
    int a;
    int b;
    int res;
};
extern Entry_9565b0 g_9565b0[];
extern int g_956a68[];

void FUN_429920(int id, int v)
{
    if (id < 0x4b)
    {
        id -= 0x20;
        Entry_9565b0 *e = &g_9565b0[id];
        if (e->a == 0 && e->b == 2)
        {
            g_956a68[id] = v;
            e->a = 1;
            e->b = 0;
        }
    }
}

struct Item_432cf0
{
    void FUN_432cf0();
    int pad[2];
};

struct Array_433a00
{
    Item_432cf0 *data;
    int a4;
    unsigned int count;

    void FUN_433a00();
};

// NONMATCHING: register allocation (this in edi, cursor in esi).
void Array_433a00::FUN_433a00()
{
    unsigned int n = count;
    Item_432cf0 *p = data;
    for (unsigned int i = 0; i < n; i++)
    {
        p->FUN_432cf0();
        p++;
    }
    FUN_523200((int)data);
    data = 0;
    count = 0;
    a4 = 0;
}

struct Alloc_440cd0
{
    void *data;
    int kind;
};
void FUN_440d10(int);
int FUN_440d30();
void FUN_440cd0(Alloc_440cd0 **pp);
bool FUN_4f53b0();


KEEP_FUNCTION(FUN_429920)
KEEP_METHOD(void, Array_433a00, FUN_433a00, ())
KEEP_METHOD(void, Stack_446fc0, FUN_446fc0, ())

struct RaceSlot6c
{
    char pad[0x3c];
    unsigned int time;
    char rest[0x2c];
};

struct RaceTable_456790
{
    unsigned int count;

    int FUN_456790();
};

int RaceTable_456790::FUN_456790()
{
    bool found = false;
    unsigned int best = 0;
    RaceSlot6c *s = (RaceSlot6c *)this;
    for (unsigned int i = 0; i < count; i++, s++)
    {
        unsigned int t = s->time;
        if (t > 0)
        {
            if (found)
            {
                if (t < best)
                    best = t;
            }
            else
            {
                found = true;
                best = t;
            }
        }
    }
    if (found)
        return best - g_7f1938 + 0x256;
    return 0;
}

void FUN_4406f0(int, int, bool, float);

struct Obj_48c220
{
    int started;

    void FUN_48c220(int a, int b, char c);
};

void Obj_48c220::FUN_48c220(int a, int b, char c)
{
    if (started == 0)
    {
        started = 1;
        FUN_49fa60();
        FUN_4406f0(a, b, c == 0, 0.25f);
        FUN_440110(0x181, 0xd);
    }
}

struct Entry13
{
    char a;
    char b;
    char rest[0x11];
};
extern Entry13 g_84481c[];
void FUN_47fc50(int, int, char *);

// NONMATCHING: the EXE takes the course in ebx (register convention).
void FUN_4ba280(int course)
{
    int i = 0;
    for (Entry13 *e = g_84481c; e < &g_84481c[2]; e++, i++)
    {
        e->a = FUN_47fcc0(course, i);
        e->b = FUN_47fd00(course, i);
        FUN_47fc50(course, i, e->rest);
    }
}

struct Obj_4d9460
{
    char pad[0x38];
    Obj_51bc30 a;
    char pad2[0x150 - 0x38 - sizeof(Obj_51bc30)];
    Obj_465250 c;
    char pad3[0x1f0 - 0x151];
    Obj_465250 d;
    char pad4[0x290 - 0x1f1];
    Obj_465250 b;
    char pad5[0x332 - 0x291];
    char b332;
    char pad6[9];
    Inner_51c600 e;

    void FUN_4d9460();
};

void Obj_4d9460::FUN_4d9460()
{
    a.FUN_51bc30();
    b.FUN_465250();
    c.FUN_465250();
    d.FUN_465250();
    e.FUN_51c600();
    b332 = 0;
}

struct Approach_4e0a70
{
    float value;
    float step;
    float target;

    float FUN_4e0a70();
};

float Approach_4e0a70::FUN_4e0a70()
{
    value += step;
    if (0.0f > step && target > value)
        value = target;
    else if (step > 0.0f && value > target)
        value = target;
    return value;
}

KEEP_METHOD(int, RaceTable_456790, FUN_456790, ())
KEEP_METHOD(void, Obj_48c220, FUN_48c220, (int, int, char))
KEEP_METHOD(void, Obj_4d9460, FUN_4d9460, ())
KEEP_METHOD(float, Approach_4e0a70, FUN_4e0a70, ())

extern unsigned int g_5ce954[];

struct Global_7c23e0
{
    int FUN_4e9de0(int, unsigned int);
};
extern Global_7c23e0 g_7c23e0;

int FUN_4ea030(int k, int arg)
{
    int last = 0;
    for (unsigned int i = 0; i < g_5ce954[k]; i++)
    {
        if (g_7c23e0.FUN_4e9de0(arg, i) != 7)
            last = i + 1;
    }
    return last;
}

void FUN_4ef800();
void FUN_449a60(void *, const void *, unsigned int);
extern char g_84bd08[];

int FUN_4efb50(int p)
{
    if (g_84ce68 == 0)
    {
        if (p == 0)
        {
            FUN_4ef800();
            g_84ce68 = 1;
            return 0;
        }
        FUN_449a60(g_84bd08, (const void *)p, 0x60);
        g_84ce68 = 1;
    }
    return 0;
}

struct Obj_4f1ca0
{
    int a0;
    int a4;
    unsigned int active : 1;
    unsigned int mode : 5;
    unsigned int rest : 26;
    float fc;
    float f10;
    float f14;
    float f18;
    float f1c;
    char pad[0x34];
    int a54;

    Obj_4f1ca0 *FUN_4f1ca0();
};

Obj_4f1ca0 *Obj_4f1ca0::FUN_4f1ca0()
{
    active = 1;
    mode = 0;
    fc = 0.0f;
    f10 = 0.0f;
    f14 = 0.0f;
    f18 = 1.0f;
    f1c = 0.0f;
    a0 = 0;
    a54 = 0;
    return this;
}

extern int g_6a81e4;

struct Slot350
{
    char pad[0x33c];
    int state;
    int pad2;
    float value;
    char rest[0x350 - 0x348];
};

struct Obj_4f1e80
{
    char pad[0x74];
    Slot350 *slots;

    void FUN_4f1e80(unsigned char i, float v);
};

void Obj_4f1e80::FUN_4f1e80(unsigned char i, float v)
{
    Slot350 *s = slots;
    if (g_6a81e4)
        s[i].state = 2;
    s[i].value = v;
}

struct Rank16
{
    int v[4];
};
extern Rank16 g_8504c0[][5][10];

inline void CopyRank(Rank16 *dst, const Rank16 *src)
{
    *dst = *src;
}

// NONMATCHING: register allocation (esi/edi chosen for the copy in the EXE).
void FUN_4f3910(Rank16 *out, int a, int b, int c)
{
    CopyRank(out, &g_8504c0[a][b][c]);
}

inline void CopyVec(IntVec3 *dst, const IntVec3 *src)
{
    *dst = *src;
}

struct Obj_51bf10
{
    float x, y, z;
    float px, py, pz;
    char pad[0xc];
    char b24;
    char pad25[3];
    int a28;
    int a2c;
    int pad30;
    int a34;
    int a38;

    void FUN_51bf10();
};

// NONMATCHING: register allocation (esi/edi chosen for the copy in the EXE).
void Obj_51bf10::FUN_51bf10()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    CopyVec((IntVec3 *)&px, (IntVec3 *)&x);
    a28 = 0;
    a2c = 0xff8f268f;
    a34 = 0;
    b24 = 0;
    a38 = 0;
}

KEEP_FUNCTION(FUN_4ea030)
KEEP_FUNCTION(FUN_4efb50)
KEEP_METHOD(Obj_4f1ca0 *, Obj_4f1ca0, FUN_4f1ca0, ())
KEEP_METHOD(void, Obj_4f1e80, FUN_4f1e80, (unsigned char, float))
KEEP_FUNCTION(FUN_4f3910)
KEEP_METHOD(void, Obj_51bf10, FUN_51bf10, ())

void Obj_434c60::FUN_434bc0(int a, int b)
{
    // same repeated store as 434c10
    a16b8 = a;
    a16d0 = 1;
    b16cd = 0;
    a16b8 = a;
    a16bc = b;
    a16dc = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
}

void Obj_434c60::FUN_434c10(int a, int b)
{
    // the repeated store is what makes 3052 load a into edx and store it first, as the EXE does
    a16b8 = a;
    a16d0 = 2;
    b16cd = 0;
    a16b8 = a;
    a16bc = b;
    a16dc = 0;
    inner.FUN_48f8e0();
    inner.value = 1;
}

extern int g_638ea0;

void FUN_4527a0()
{
    FUN_448fd0(0x100, 0);
    FUN_40ec60(-1);
    FUN_4489c0();
    FUN_4f2210();
    FUN_401030(0);
    FUN_4285a0(g_638ea0);
    FUN_42dfb0(0x43);
    FUN_4299c0(0x43);
}

struct Item_456670
{
    unsigned short id;
    short pad;
    int pad2;
    int state;
};

struct Obj_456670
{
    Item_456670 *item;
    int id;
    char pad[0x4c];
    int start;

    bool FUN_456670();
};

bool Obj_456670::FUN_456670()
{
    int d = g_7f1938 - start;
    if (!FUN_4f53b0())
        d = 0;
    if (item->id == id && (item->state == 3 || item->state == 4) && d < 0xff)
        return true;
    return false;
}

int FUN_45aef0()
{
    if (g_7f1964)
    {
        FUN_440cd0((Alloc_440cd0 **)&g_7f1964);
        g_7f1958 = 0;
    }
    g_7f195c = 0;
    g_7f1960 = 2;
    g_7f196c = 15;
    return 0;
}

extern void *g_81373c;
extern int g_813744;
extern void *g_813740_p;

void FUN_47ed40()
{
    g_81043c = 0;
    g_813744 = 0;
    if (g_81373c)
    {
        free(g_81373c);
        g_81373c = 0;
    }
    if (g_813740_p)
    {
        free(g_813740_p);
        g_813740_p = 0;
    }
}

void FUN_48ca40(char *o, const char *format, ...)
{
    char text[0x400];
    va_list args;
    va_start(args, format);
    _vsnprintf(text, 0x400, format, args);
    FUN_48ee80((Text_48ee80 *)(o + 0x4d4), text);
}

void FUN_4afc70(unsigned int *flags)
{
    if (*flags & 1)
        *flags &= ~1u;
    if (*flags & 2)
        *flags &= ~2u;
    if (*flags & 4)
        *flags &= ~4u;
    if (*flags & 8)
        *flags &= ~8u;
    if (*flags & 0x10)
        *flags &= ~0x10u;
}

KEEP_METHOD(void, Obj_434c60, FUN_434bc0, (int, int))
KEEP_METHOD(void, Obj_434c60, FUN_434c10, (int, int))
KEEP_METHOD(bool, Obj_456670, FUN_456670, ())
KEEP_FUNCTION(FUN_48ca40)
KEEP_FUNCTION(FUN_4afc70)

void FUN_4556e0(char);
extern Stack_446fc0 g_84a320;
extern int g_84a318;

void FUN_4bfdb0()
{
    FUN_4556e0(1);
    FUN_448fd0(0x100, 0);
    g_84a318 = 0;
    g_84a320.FUN_446d90(4, 0x295, 8, 0x296, -1, -1, -1, -1);
}

struct Obj_4e8a30
{
    char pad[0x34];
    Item_a0 items[10];

    void FUN_4e8a30();
};

void Obj_4e8a30::FUN_4e8a30()
{
    items[9].inner.FUN_465250();
    for (int i = 0; i < 7; i++)
        items[i].inner.FUN_465250();
    items[7].inner.FUN_465250();
    items[8].inner.FUN_465250();
}

struct Car_4fbb30
{
    char pad[0x314];
    Car_4fbb30 *next;
    char pad2[0xb64 - 0x318];
    short wb64;
    char pad3[0xc5c - 0xb66];
    unsigned char flags;
};

struct Obj_4fbb30
{
    char pad[0x7660];
    Car_4fbb30 *head;

    Car_4fbb30 *FUN_4fbb30();
};

// NONMATCHING: loop rotation (EXE jumps back to the head test), likely 3052 vs 3077
Car_4fbb30 *Obj_4fbb30::FUN_4fbb30()
{
    Car_4fbb30 *found = 0;
    Car_4fbb30 *c = head;
    if (c)
    {
        while ((c = c->next) != 0)
        {
            if (!(c->flags & 1) && c->wb64 <= 0)
                found = c;
        }
    }
    return found;
}

struct Sub19
{
    int v[19];

    void Clear()
    {
        v[0] = 0;
        v[1] = 0;
        v[2] = 0;
        v[3] = 0;
        v[4] = 0;
        v[5] = 0;
        v[6] = 0;
        v[7] = 0;
        v[8] = 0;
        v[9] = 0;
        v[10] = 0;
        v[11] = 0;
        v[12] = 0;
        v[13] = 0;
        v[14] = 0;
        v[15] = 0;
        v[16] = 0;
        v[17] = 0;
        v[18] = 0;
    }
};

struct Obj_4fd490
{
    char pad[0x75a0];
    Sub19 sub;

    void FUN_4fd490();
};

// NONMATCHING: the EXE clears through a base pointer (disp8 encoding).
void Obj_4fd490::FUN_4fd490()
{
    sub.Clear();
}

struct Entry_897d30
{
    int active;
    int a;
    int b;
    int c;
    int high;
    int low;
};
extern Entry_897d30 g_897d30[];

void FUN_4044f0(int i, int a, int b, int c, unsigned int flags)
{
    Entry_897d30 *e = &g_897d30[i];
    e->active = flags != 0;
    e->high = (flags >> 28) & 1;
    e->low = flags & 0xf;
    e->a = a;
    e->b = b;
    e->c = c;
}

struct Buf_423100
{
    char pad[0x130];
    char *data;
    int size;
    char dirty;
};

bool __stdcall FUN_423100(Buf_423100 *b, int offset, unsigned int length, const void *src)
{
    if (offset >= 0 && offset + (int)length < b->size)
    {
        memcpy(b->data + offset, src, length);
        b->dirty = 1;
        return true;
    }
    return false;
}

void FUN_4103f0(int, int);

struct Obj_44c4b0
{
    char pad[0x48];
    int main;
    int extra[3];
};

struct Holder_44c4b0
{
    char pad[0x14];
    Obj_44c4b0 *obj;
};
extern Holder_44c4b0 *g_7d3188_h;

void FUN_44c4b0()
{
    Obj_44c4b0 *o = g_7d3188_h->obj;
    for (int i = 0; i < 3; i++)
    {
        if (o->extra[i] != -1)
            FUN_4103f0(o->extra[i], 5);
    }
    if (o->main != -1)
        FUN_4103f0(o->main, 10);
}

KEEP_METHOD(void, Obj_4e8a30, FUN_4e8a30, ())
KEEP_METHOD(Car_4fbb30 *, Obj_4fbb30, FUN_4fbb30, ())
KEEP_METHOD(void, Obj_4fd490, FUN_4fd490, ())
KEEP_FUNCTION(FUN_4044f0)

struct Entry_44bf30
{
    char pad0[0x1c];
    int a;
    int b;
    char pad24[0x54];
};

void FUN_44bf30(Entry_44bf30 *e, int n)
{
    for (int i = n; i > 1; i--)
    {
        int j = rand() % i;
        int t = e[i - 1].a;
        e[i - 1].a = e[j].a;
        e[j].a = t;
        t = e[i - 1].b;
        e[i - 1].b = e[j].b;
        e[j].b = t;
    }
}

struct Curve_454fc0
{
    float a, b, c, d;
    int base;
};

// NONMATCHING: EXE squares in SSE, spills t and t*t to the argument slots, then evaluates in x87
float FUN_454fc0(Curve_454fc0 *p, int x)
{
    float t = (float)(x - p->base);
    float t2 = t * t;
    return t2 * t * p->a + t2 * p->b + t * p->c + p->d;
}
KEEP_FUNCTION(FUN_454fc0)

extern char g_7df108;

int FUN_455350()
{
    int count = 0;
    int i;
    if (g_7df108)
        return 0;
    for (i = 0; i < g_7df10a; i++)
    {
        if (((char *)FUN_42e030(i))[0x14])
            count++;
    }
    return count;
}

struct Table_4575b0
{
    unsigned count;
    int pad4;
    struct
    {
        int key;
        char pad4[0x68];
    } e[1];

    int find(int key)
    {
        unsigned i;
        for (i = 0; i < count; i++)
        {
            if (key == e[i].key)
                return i;
        }
        return -1;
    }
    char FUN_456ae0(int i);
};
extern Table_4575b0 g_7de418_t;

int FUN_4575b0(int key)
{
    int i = g_7de418_t.find(key);
    if (i == -1)
        return 0;
    return g_7de418_t.FUN_456ae0(i) != 0;
}
KEEP_FUNCTION(FUN_4575b0)

void FUN_448990(void *p);
extern void *g_64f090[14];

struct Obj_481540
{
    char pad0[0xb0];
    int loaded[14];
    int e8;

    void FUN_481540();
};

void Obj_481540::FUN_481540()
{
    int i;
    for (i = 0; i < 14; i++)
    {
        if (loaded[i] == 1)
        {
            FUN_448990(g_64f090[i]);
            loaded[i] = 0;
        }
    }
    e8 = 0;
}
KEEP_METHOD(void, Obj_481540, FUN_481540, ())

struct Base_521910
{
    Base_521910();
};
extern char g_5e5858[];

struct Obj_5070b0 : Base_521910
{
    void *vtbl;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    char pad28[0x40];
    float f68;
    int f6c;
    char pad70[0xc];
    int f7c;
    int f80;

    __declspec(dllexport) Obj_5070b0();
};

Obj_5070b0::Obj_5070b0()
{
    f7c = 0;
    f80 = 0;
    fc = 0;
    f18 = 0;
    f20 = 0;
    f24 = 0;
    f6c = 0;
    vtbl = g_5e5858;
    f8 = 0x18;
    f10 = -1;
    f68 = 0.0f;
}

struct Mesh_50e9a0
{
    char pad0[0x72];
    short count;
};

struct Src_50e9a0
{
    char pad0[0x58];
    Mesh_50e9a0 *mesh;
};

struct Item_50e9a0
{
    char bytes[0x2c];
};

struct Obj_50e9a0
{
    char pad0[0x8a4];
    Item_50e9a0 items[1];

    void FUN_50dbe0(Src_50e9a0 *src, Item_50e9a0 *item, int flag);
    void FUN_50e9a0(Src_50e9a0 *src);
};

void Obj_50e9a0::FUN_50e9a0(Src_50e9a0 *src)
{
    Mesh_50e9a0 *mesh = src->mesh;
    int i;
    for (i = 0; i < mesh->count; i++)
        FUN_50dbe0(src, &items[i], 1);
}
KEEP_METHOD(void, Obj_50e9a0, FUN_50e9a0, (Src_50e9a0 *))

struct Key_519920
{
    char pad0[0x24];
    short animated;
    char pad26[0x1a];
    float value;
    int pad44;
};

float FUN_522c20(Key_519920 *key, int time);

// NONMATCHING: EXE bases the key pointer at +0x40 and loads time into ebx
void FUN_519920(Key_519920 *keys, int time, float *out)
{
    int n = 3;
    do
    {
        if (keys->animated)
            *out = FUN_522c20(keys, time);
        else
            *out = keys->value;
        out++;
        keys++;
    } while (--n);
}
KEEP_FUNCTION(FUN_519920)

struct Vec3_51c000
{
    float x, y, z;
};

inline void copy_51c000(Vec3_51c000 *d, const Vec3_51c000 *s)
{
    *d = *s;
}

struct Obj_51c000
{
    Vec3_51c000 pos;
    Vec3_51c000 prev;
    char pad18[0xc];
    char b24;
    char pad25[3];
    int f28;
    int f2c;
    int pad30;
    int f34;
    int f38;

    __declspec(dllexport) Obj_51c000();
};

// NONMATCHING: register choice for the vector copy (esi/edi in the EXE).
Obj_51c000::Obj_51c000()
{
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    prev = pos;
    f28 = 0;
    f2c = 0xff8f268f;
    f34 = 0;
    b24 = 0;
    f38 = 0;
}

struct Rect_5207f0
{
    int a, b, c, d;

    void clear()
    {
        a = 0;
        b = 0;
        c = 0;
        d = 0;
    }
};

struct Obj_5207f0
{
    char b0;
    char pad1[0x17];
    Rect_5207f0 r18;
    short w28;
    char b2a;
    char b2b;
    int f2c;
    int pad30;
    int f34;
    int f38;
    int f3c;
    char pad40[0x28];
    int f68;
    char pad6c[8];
    int f74;
    int f78;
    int f7c;
    char b80;

    void FUN_5207f0();
};

// NONMATCHING: EXE takes a separate zero register and base pointer for the 0x18 block (3052 folds them)
void Obj_5207f0::FUN_5207f0()
{
    b0 = 0;
    r18.clear();
    w28 = 0;
    b2a = 0;
    b2b = 0;
    f2c = 0;
    f34 = 0;
    f38 = -1;
    f3c = -1;
    b80 = 0;
    f68 = 0;
    f74 = 0;
    f78 = 0;
    f7c = 0;
}
KEEP_METHOD(void, Obj_5207f0, FUN_5207f0, ())

struct Table_406680
{
    unsigned *data;
    int pad4;
    unsigned count;
};

struct Slot_406680
{
    Table_406680 *table;
    char pad4[0x20];
    int **values;
};

void FUN_406680(unsigned id, int v)
{
    unsigned hi = id >> 16;
    unsigned lo = id & 0xffff;
    Slot_406680 *s;
    if (hi > 0 && hi < 0x223)
    {
        s = (Slot_406680 *)FUN_448810(hi);
        if (s->table && s->values && lo < s->table->count)
            (*s->values)[lo] = v;
    }
}
KEEP_FUNCTION(FUN_406680)

extern int g_89edbc;
extern int g_89edc0;
extern int g_89edc4;

void FUN_4103a0(int on, unsigned char flags)
{
    g_89edbc = on;
    g_89edc0 = 0;
    g_89edc4 = 0;
    if (on)
    {
        if (flags & 4)
            g_89edc4 = 1;
        if (flags & 8)
        {
            g_89edc4 = 2;
            g_89edc0 = 1;
        }
    }
}
KEEP_FUNCTION(FUN_4103a0)

extern int g_956938[];

int FUN_4299c0(int id)
{
    Entry_9565b0 *e;
    id -= 0x20;
    e = &g_9565b0[id];
    if (e->res)
    {
        FUN_440cd0(&e->res);
        g_956938[id] = 0;
    }
    e->a = 0;
    e->b = 2;
    return 0;
}
KEEP_FUNCTION(FUN_4299c0)

void FUN_429a70()
{
    int i;
    for (i = 0; i < 43; i++)
    {
        Entry_9565b0 *e = &g_9565b0[i];
        if (e->res)
        {
            FUN_440cd0(&e->res);
            g_956938[i] = 0;
        }
        e->a = 0;
        e->b = 2;
    }
}
KEEP_FUNCTION(FUN_429a70)

extern int g_956c58[75];

// NONMATCHING: EXE counts down in eax with the pointer in edx based at +0x14
void FUN_42de60()
{
    int i;
    Table_956d88 *t;
    memset(g_956d88, 0, sizeof(Table_956d88) * 75);
    memset(g_956c58, 0, sizeof(g_956c58));
    t = g_956d88;
    for (i = 75; i; i--, t++)
    {
        t->pad = 0;
        t->type = 0;
        ((int *)t)[5] = 3;
    }
}
KEEP_FUNCTION(FUN_42de60)

struct Array_433940
{
    void *data;
    int count;
    int cap;

    __declspec(dllexport) Array_433940(const Array_433940 &o);
    void FUN_433a40(void *dst, const void *src, int n);
};

void *FUN_5231d0(int size);

// NONMATCHING: shl for the size where the EXE uses lea (instruction selection).
Array_433940::Array_433940(const Array_433940 &o)
{
    void *p;
    count = o.count;
    cap = o.cap;
    p = FUN_5231d0(o.count * 8);
    FUN_433a40(p, o.data, o.cap);
    data = p;
}

struct Global_830d48
{
    char pad0[0x10];
    int a;
    int b;
};
extern Global_830d48 *g_830d48;

struct Obj_434cd0
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[0x16a8];
    int f16b8;
    int f16bc;
    char pad16c0[0xd];
    char b16cd;
    char pad16ce[2];
    int f16d0;
    char pad16d4[8];
    int f16dc;

    void FUN_434cd0();
};

// NONMATCHING: eax/edx swapped between the zero and the global pointer (register allocation)
void Obj_434cd0::FUN_434cd0()
{
    Global_830d48 *g;
    f16d0 = 5;
    b16cd = 0;
    g = g_830d48;
    f16b8 = g->a;
    f16bc = g->b;
    f16dc = 0;
    task.FUN_48f8e0();
    task.value = 1;
}
KEEP_METHOD(void, Obj_434cd0, FUN_434cd0, ())

int *Obj_453c60::FUN_453cd0()
{
    Node_453c60 *n;
    if (b4)
        return g_830bec.pad[0] ? &g_830bec.pad[0] : 0;
    for (n = head; n; n = n->next)
    {
        if ((n != &g_830bec || b5) && n->pad[0])
            return &n->pad[0];
    }
    return 0;
}
KEEP_METHOD(int *, Obj_453c60, FUN_453cd0, ())

int FUN_45b380(char c)
{
    int r = 0;
    switch (c)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
    case 12:
    case 15:
    case 17:
    case 18:
    case 24:
        r = 1;
    }
    return r;
}
KEEP_FUNCTION(FUN_45b380)

void FUN_428800(int index, int v);

struct Obj_465290
{
    char pad0[8];
    int particle;
    char padc[0x14];
    int f20;
    int f24;
    char pad28[0x14];
    int f3c;

    void FUN_465290(int v);
};

void Obj_465290::FUN_465290(int v)
{
    if (particle != -1)
    {
        if (!f24)
        {
            if (v)
                FUN_428800(particle, 0);
            else
                FUN_428800(particle, f3c);
        }
        f20 = v;
    }
}
KEEP_METHOD(void, Obj_465290, FUN_465290, (int))

extern int g_83616c;
extern int g_836164;
extern int g_836168;
extern int g_8361b8;
struct State_836154
{
    int a[4];
    int f10;
    int f14;
    int f18;
    int pad1c[2];
    int f24[15];
    char b60;
    char pad61[3];
    int f64;
};
extern State_836154 g_836154_state;

// NONMATCHING: zero stores scheduled before the first-group stores (3052)
void FUN_495740()
{
    g_836154_state.b60 = 1;
    g_836154_state.f18 = 1;
    g_836154_state.f10 = 0;
    g_836154_state.f14 = 0;
    g_836154_state.f64 = 0;
    memset(g_836154_state.f24, 0, sizeof(g_836154_state.f24));
    g_836154_state.a[0] = 0;
    g_836154_state.a[1] = 0;
    g_836154_state.a[2] = 0;
    g_836154_state.a[3] = 0;
}
KEEP_FUNCTION(FUN_495740)

struct List_4eda60
{
    int cur;
    int count;
    Node_4ed020 *head;

    Node_4ed020 *at(int i)
    {
        Node_4ed020 *n = head;
        int j = 0;
        while (n)
        {
            if (j == i)
                return n;
            n = n->next;
            j++;
        }
        return 0;
    }
    void FUN_4eda60();
    void FUN_4ed080(Node_4ed020 *n);
    void FUN_4ed250();
    void FUN_4ed390(int i);
};

void List_4eda60::FUN_4eda60()
{
    Node_4ed020 *n = head;
    while (n)
    {
        Node_4ed020 *cur = n;
        cur->sub.FUN_465250();
        n = cur->next;
        cur->next = 0;
        delete cur;
    }
    head = 0;
    count = 0;
}
KEEP_METHOD(void, List_4eda60, FUN_4eda60, ())

void FUN_42cc00(int x, int y);
void FUN_42ccc0(int c);
void FUN_42ccc0(unsigned char c);

void FUN_4b9200(const unsigned char *s, int x, int y, int step)
{
    while (*s)
    {
        FUN_42cc00(x, y);
        FUN_42ccc0(*s++);
        x += step;
    }
}
KEEP_FUNCTION(FUN_4b9200)

struct Singleton_4bfb20
{
    char pad0[0x518];
    int busy;
};
Singleton_4bfb20 *FUN_4035f0_b();

inline bool can_start_4bfb20(unsigned int bits)
{
    if (FUN_4035f0_b()->busy <= 0 && FUN_4536f0(bits))
        return true;
    return false;
}

int FUN_4bfb20()
{
    if (can_start_4bfb20(1) || can_start_4bfb20(4))
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4bfb20)

struct Part_48c450
{
    void FUN_48c450();
};

struct Part_48e440
{
    void FUN_48e440();
};

struct Part_446830
{
    void FUN_446830();
};

struct Menu_4d40c0
{
    char pad0[0x37c];
    int f37c;
    Part_48e440 p380;
    char pad381[0x657];
    Part_446830 p9d8;
    char pad9d9[0xcb];
    Part_48c450 paa4;

    void FUN_4d3ee0(int id);
    void FUN_4d40c0();
    void FUN_4d4180();
};

void Menu_4d40c0::FUN_4d40c0()
{
    FUN_482e70(0);
    paa4.FUN_48c450();
    p380.FUN_48e440();
    p9d8.FUN_446830();
    FUN_4d3ee0(0x15);
    f37c = 0;
}
KEEP_METHOD(void, Menu_4d40c0, FUN_4d40c0, ())

void Menu_4d40c0::FUN_4d4180()
{
    paa4.FUN_48c450();
    FUN_482e70(0);
    p380.FUN_48e440();
    p9d8.FUN_446830();
    FUN_4d3ee0(0x21);
    f37c = 0;
}
KEEP_METHOD(void, Menu_4d40c0, FUN_4d4180, ())

struct Name_5cc200
{
    int a;
    int b;
    int text;
};
extern Name_5cc200 g_5cc200[144];
extern char g_84b100[];

void __stdcall FUN_4d6860(int a)
{
    int i;
    for (i = 0; i < 144; i++)
    {
        if (g_5cc200[i].a == a)
        {
            sprintf(g_84b100, (const char *)FUN_465eb0(g_5cc200[i].text));
            return;
        }
    }
}
KEEP_FUNCTION(FUN_4d6860)

void __stdcall FUN_4d68b0(int b)
{
    int i;
    for (i = 0; i < 144; i++)
    {
        if (g_5cc200[i].b == b)
        {
            sprintf(g_84b100, (const char *)FUN_465eb0(g_5cc200[i].text));
            return;
        }
    }
}
KEEP_FUNCTION(FUN_4d68b0)

extern int g_7b17f8;
extern unsigned char g_7c27d4;
extern char g_698af9;
void FUN_448520(int v);

struct Course_4e1a70
{
    int a;
    int b;
    int c;
};

struct Obj_4e1a70
{
    char pad0[0x35];
    char b35;
    char pad36[2];
    int f38;
    int f3c;
    char pad40[8];
    int f48;
    int f4c;
    char pad50[4];
    char b54;
    char pad55[0x9c3f];
    Course_4e1a70 courses[1];

    void FUN_4e1a70();
};

// NONMATCHING: EXE keeps -1 in edx for the store and the compare (3052 uses immediates)
void Obj_4e1a70::FUN_4e1a70()
{
    int v;
    char c;
    b35 = 0;
    f38 = 0;
    f3c = -1;
    f4c = 0;
    v = g_7b17f8;
    f48 = v;
    if (v != -1 && !(g_7c27d4 & 1))
    {
        c = b54;
        g_698af9 = c;
        FUN_448520(courses[c].a);
    }
}
KEEP_METHOD(void, Obj_4e1a70, FUN_4e1a70, ())

struct Entry_4f1210
{
    int pad0;
    int value;
    int offset;
};

struct Table_4f1210
{
    Entry_4f1210 *entries;
    int *base;
};

int FUN_4f1210(char *key, Table_4f1210 *t)
{
    int *base = t->base;
    int i;
    for (i = 0; i < *base; i++)
    {
        if ((char *)base + t->entries[i].offset == key)
            return t->entries[i].value;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4f1210)

struct Item_40b760
{
    int a;
    int b;
    char pad8[0x18];
};

struct Batch_40b760
{
    int count;
    int pad4;
    Item_40b760 items[9];
};
extern Batch_40b760 g_89b638[];
extern int g_89bc00;
extern int g_89b5e4[];

void FUN_40b760(int i, int a, int b)
{
    Item_40b760 *e = &g_89b638[i].items[g_89b638[i].count++];
    g_89bc00 = 1;
    g_89b5e4[i] = 0x1b;
    e->a = a;
    e->b = b;
}

char Singleton_4035f0::FUN_4454b0(int type, int v)
{
    if (type == 5)
        return 1;
    if (type == 2 || type == 3 || type == 1)
        FUN_445160(v, 1);
    else if (type == 4)
        FUN_4442a0(v, 1);
    return 0;
}
KEEP_METHOD(char, Singleton_4035f0, FUN_4454b0, (int, int))

extern int g_7f92c0;
char FUN_48b320();
void FUN_467340(char c, int a, int b);

void FUN_4686c0()
{
    if (g_7f92c0)
    {
        char c;
        int buffer[64];
        c = FUN_48b320();
        FUN_466be0(buffer, c, 1);
        FUN_467340(c, 1, 0);
        FUN_416830();
    }
}
KEEP_FUNCTION(FUN_4686c0)

struct Slot_804480
{
    char bytes[0x1030];
};
struct Slot_80a670
{
    char bytes[0x70c];
};
extern Slot_804480 g_804480[][6];
extern Slot_80a670 g_80a670[][12];

void *FUN_4700d0(int kind, int a, int b)
{
    if (!kind)
    {
        if (b >= 6)
            return 0;
        return &g_804480[a][b];
    }
    return &g_80a670[a][b];
}
KEEP_FUNCTION(FUN_4700d0)

struct Node_48e200
{
    int pad0;
    int ready;
    int active;
    char padc[0x5d0];
    Node_48e200 *next;
};

struct List_48e200
{
    int cur;
    int count;
    Node_48e200 *head;

    Node_48e200 *at(int i)
    {
        Node_48e200 *n = head;
        int j = 0;
        while (n)
        {
            if (j == i)
                return n;
            n = n->next;
            j++;
        }
        return 0;
    }
    int FUN_48e200();
    void FUN_48dc10(int beep);
    void FUN_48dd50(int i);
};

int List_48e200::FUN_48e200()
{
    int missing = 0;
    int i;
    for (i = 0; i < count; i++)
    {
        if (!at(i)->ready)
            missing++;
    }
    return count - missing;
}
KEEP_METHOD(int, List_48e200, FUN_48e200, ())

void Writer_491900::FUN_491940(const char *src, int count)
{
    const char *s = src;
    for (; count; count--)
    {
        if (*s != data[pos])
            dirty = 1;
        data[pos] = *s;
        pos++;
        s++;
    }
    if (pos > size)
        size = pos;
}
KEEP_METHOD(void, Writer_491900, FUN_491940, (const char *, int))

extern char g_7d68bc;
void FUN_454a70();

char Obj_4942b0::FUN_4946e0()
{
    a24 = 0;
    g_7d68ca = 0;
    a14 = 0;
    inner.FUN_48f8e0();
    if (g_7d68bc)
    {
        g_7d68d8 = 10;
        FUN_454a70();
        return 1;
    }
    return FUN_494410();
}
KEEP_METHOD(char, Obj_4942b0, FUN_4946e0, ())

struct Sound_5c2258
{
    int id;
    int sound;
};
extern Sound_5c2258 g_5c2258[];

inline int sound_of_499bb0(char id)
{
    int j;
    for (j = 0;; j++)
    {
        if (g_5c2258[j].id >= 0 && g_5c2258[j].id == id)
            return g_5c2258[j].sound;
    }
}

void FUN_499bb0()
{
    int i;
    for (i = 0; i < 0x2c; i++)
    {
        if (g_8367c0[i])
        {
            FUN_448990((void *)sound_of_499bb0((char)i));
            g_8367c0[i] = 0;
        }
    }
}
KEEP_FUNCTION(FUN_499bb0)

struct Race_799c28
{
    int pad0;
    int mode;
    char pad8[0x11];
    char course;
};
extern Race_799c28 *g_799c28;
extern unsigned char g_79fb4c;
extern int g_84a2e8[];

void FUN_4bfa20()
{
    Race_799c28 *r = g_799c28;
    if (g_78026c == 10 && (g_79fb4c & 3) == 2 && r->mode == 5)
    {
        if (g_84a2e8[r->course] == 2)
        {
            g_84a318 = 2;
            return;
        }
    }
    g_84a318 = 0;
}
KEEP_FUNCTION(FUN_4bfa20)

void Obj_50afb0::FUN_510fc0(Owner_58 *o)
{
    Lists_58 *l;
    g_85b350 = 0;
    l = o->lists;
    for (int i = 0; l->list74; i++)
    {
        if (l->list74[i].id == -1)
            break;
        FUN_521a20(&l->list74[i], o);
    }
}
KEEP_METHOD(void, Obj_50afb0, FUN_510fc0, (Owner_58 *))

void Obj_50afb0::FUN_511b50(Owner_58 *o)
{
    Lists_58 *l;
    g_85b350 = 0;
    l = o->lists;
    for (int i = 0; l->list78; i++)
    {
        if (l->list78[i].id == -1)
            break;
        FUN_521a20(&l->list78[i], o);
    }
}
KEEP_METHOD(void, Obj_50afb0, FUN_511b50, (Owner_58 *))

struct Entry_5c9204
{
    void *next;
    int pad4;
    int key;
};
extern signed char g_689fa8[];
extern Entry_5c9204 *g_5c9204[];


struct Voice_4e0d80
{
    Obj_465250 sound;
    char pad1[0x9f];
};

struct Group_4e0d80
{
    Voice_4e0d80 voices[4];
    char pad280[0x225c - 0x280];
};

struct Obj_4e0d80
{
    char pad0[0x555c];
    Group_4e0d80 groups[3];

    void FUN_4e0d80();
};

void Obj_4e0d80::FUN_4e0d80()
{
    int i;
    for (i = 0; i < 3; i++)
    {
        groups[i].voices[0].sound.FUN_465250();
        groups[i].voices[1].sound.FUN_465250();
        groups[i].voices[2].sound.FUN_465250();
        groups[i].voices[3].sound.FUN_465250();
    }
}
KEEP_METHOD(void, Obj_4e0d80, FUN_4e0d80, ())

extern "C" __declspec(dllimport) void *__stdcall CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, void *);
extern "C" __declspec(dllimport) DWORD __stdcall SuspendThread(void *thread);
extern char g_95b008[];
extern void *g_752fdc;
extern void *g_955ad8;
extern char g_95b004;

// NONMATCHING: EXE keeps zero in ebx for the pushes and the flag store
DWORD __stdcall FUN_424090(void *)
{
    for (;;)
    {
        if (g_95b008[0])
            g_752fdc = CreateFileA(g_95b008, 0x80000000, 1, 0, 3, 0x60000000, 0);
        g_95b004 = 0;
        SuspendThread(g_955ad8);
    }
}
KEEP_FUNCTION(FUN_424090)

struct Vec_426ac0
{
    float x, y, z;
};

int FUN_426ac0(const Vec_426ac0 *v)
{
    if (_isnan(v->x) || _isnan(v->y) || _isnan(v->z))
        return 1;
    return 0;
}

extern int g_956a68[];

// NONMATCHING: third loop reuses eax=0 from the fill in the EXE
void FUN_429820()
{
    int i;
    for (i = 0; i < 75; i++)
        g_956a68[i] = 1;
    for (i = 0; i < 75; i++)
        g_956938[i] = 0;
    for (i = 0; i < 75; i++)
    {
        g_9565b0[i].a = 0;
        g_9565b0[i].b = 2;
    }
}
KEEP_FUNCTION(FUN_429820)

struct Entry_59980c
{
    int key;
    char rest[0x14];
};
extern Entry_59980c g_59980c[410];

int FUN_440b30(int key)
{
    int i;
    for (i = 0; i < 410; i++)
    {
        if (g_59980c[i].key == key)
            break;
    }
    return i;
}
KEEP_FUNCTION(FUN_440b30)

struct Vec3_44a430
{
    float x, y, z;
};
void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a2d0(const Vec3_44a430 *v);
void FUN_40a820(Vec3_44a430 *out, const Vec3_44a430 *v);

void FUN_44a430(float yaw, float pitch, Vec3_44a430 *v)
{
    FUN_409f30();
    FUN_40a410(pitch);
    FUN_40a3e0(yaw);
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = (-1.0f);
    FUN_40a820(v, v);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_44a430)

struct Model_4a8b50
{
    char pad0[0x40];
    Vec3_44a430 pos;
    char pad4c[8];
    unsigned char flags;
    char pad55[0x13];
    float rx;
    float ry;
    float rz;
};

void FUN_4a8b50(Model_4a8b50 *m)
{
    if (m->flags & 1)
    {
        FUN_409f30();
        FUN_40a2d0(&m->pos);
        FUN_40a410(m->ry);
        FUN_40a3e0(m->rx);
        FUN_40a440(m->rz);
        FUN_40a0d0(m);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_4a8b50)

struct Named_4eddb0
{
    char pad0[0x24];
    char name[1];

    int FUN_4eddb0(const char *s);
};

int Named_4eddb0::FUN_4eddb0(const char *s)
{
    return strcmp(name, s);
}
KEEP_METHOD(int, Named_4eddb0, FUN_4eddb0, (const char *))

struct Voice_4fd690
{
    char pad0[8];
    int particle;
    char padc[0x94];

    int FUN_4652e0();
    void FUN_465250();
};

struct Obj_4fd690
{
    char pad0[0x6228];
    Voice_4fd690 voices[11];

    void FUN_4ffec0(int v);
    void FUN_4fd690(int v);
};

void Obj_4fd690::FUN_4fd690(int v)
{
    int i;
    for (i = 0; i < 11; i++)
    {
        if (voices[i].particle != -1 && voices[i].FUN_4652e0())
        {
            voices[i].FUN_465250();
            FUN_4ffec0(v);
        }
    }
}
KEEP_METHOD(void, Obj_4fd690, FUN_4fd690, (int))


struct Obj_4fe310
{
    char pad0[0x184];
    float rate;
    char pad188[0x5ba0];
    Obj_465250 sound;
    char pad5d29[0x18fb];
    float timer;
    int active;

    void FUN_4fe310();
};

void Obj_4fe310::FUN_4fe310()
{
    if (active)
    {
        timer += rate;
        if (timer > 5.0f)
        {
            sound.FUN_465250();
            active = 0;
        }
    }
}
KEEP_METHOD(void, Obj_4fe310, FUN_4fe310, ())

extern int g_7d34c4;
extern int g_7d34a8;
extern char g_5a4574[];
void FUN_42cb90(int, int);
void FUN_42cc60(float a, float b);

void FUN_44f830(void *)
{
    if (g_7d34c4)
    {
        g_7d34a8++;
        FUN_42ca60(8);
        FUN_42cb90(3, 0x23);
        FUN_42cc60(1.0f, 1.0f);
        FUN_42cce0(g_5a4574);
    }
}
KEEP_FUNCTION(FUN_44f830)

extern int g_6591e4;
extern char g_5c18c8[];

struct Pad_48f480
{
    char a;
    char b;
};

struct Input_48f480
{
    void *vtbl;
    char pad4[8];
    short a0c[4];
    short a14[4];
    int a1c[4];
    Pad_48f480 a2c[4];

    __declspec(dllexport) Input_48f480();
};

Input_48f480::Input_48f480()
{
    int i;
    vtbl = g_5c18c8;
    for (i = 0; i < 4; i++)
    {
        a0c[i] = 0;
        a14[i] = 0;
        a1c[i] = 0;
        a2c[i].a = 0;
        a2c[i].b = 0;
    }
    g_6591e4 = 12;
}

struct Event_841ac0
{
    int a;
    int e;
    int c;
    char b;
    char d;
    char pad[2];
};
extern Event_841ac0 g_841ac0[];
extern char g_841bc9;

void FUN_49fa80(int a, char b, int c, char d, int e)
{
    g_841ac0[g_841bc9].a = a;
    g_841ac0[g_841bc9].e = e;
    g_841ac0[g_841bc9].b = b;
    g_841ac0[g_841bc9].c = c;
    g_841ac0[g_841bc9].d = d;
    g_841bc9++;
}
KEEP_FUNCTION(FUN_49fa80)

struct Record_7b17f0
{
    int words[0x103];
};
extern Record_7b17f0 *g_7b17f0;
extern Record_7b17f0 g_7c23e0_rec;

struct Obj_4e1bb0
{
    char pad0[0x9c94];
    Course_4e1a70 courses[1];

    Record_7b17f0 *FUN_4e1bb0(int i);
    Record_7b17f0 *placeholder_4e1bb0(int i);
};

// NONMATCHING: EXE reloads g_7b17f0 after the record copy
Record_7b17f0 *Obj_4e1bb0::placeholder_4e1bb0(int i)
{
    int id = courses[i].a;
    if (id == g_7b17f8)
        memcpy(&g_7b17f0[id], &g_7c23e0_rec, sizeof(Record_7b17f0));
    return &g_7b17f0[id];
}
KEEP_METHOD(Record_7b17f0 *, Obj_4e1bb0, placeholder_4e1bb0, (int))

struct Owner_513e40
{
    D3DXMATRIX *FUN_4f1ec0(int);
};
void FUN_40a220(const D3DXMATRIX *m);
void FUN_405360(int, int, int, int, int, int);

void __stdcall FUN_513e40(Owner_513e40 *o, int key, int model)
{
    D3DXMATRIX *m = o->FUN_4f1ec0(key);
    if (m && model != -1)
    {
        FUN_409ef0();
        FUN_40a220(m);
        FUN_405360(model, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_513e40)

struct Unknown_406630
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

int FUN_406630(unsigned id, Unknown_406630 *v)
{
    unsigned lo = id & 0xffff;
    Slot_406680 *s = (Slot_406680 *)FUN_448810(id >> 16);
    if (lo < s->table->count)
    {
        Unknown_406630 **items = (Unknown_406630 **)*s->values;
        if (items[lo])
        {
            items[lo]->Release();
            items[lo] = 0;
        }
        items[lo] = v;
    }
    return 0;
}
KEEP_FUNCTION(FUN_406630)

extern int g_98a644;
extern char g_98a648;
extern char g_98a700;
extern Obj_491e60 g_98a628_obj;
extern void *g_7d68ac_owner;

struct Obj_435f20
{
    void FUN_435f20(int a, char b);
};

void Obj_435f20::FUN_435f20(int a, char b)
{
    g_98a644 = a;
    g_7d68ac_owner = this;
    g_98a648 = b;
    g_98a700 = 0;
    Obj_491e60 *o = &g_98a628_obj;
    if (b)
    {
        o->v3();
        o->FUN_491e50(0);
    }
    else
        o->FUN_491e60();
}
KEEP_METHOD(void, Obj_435f20, FUN_435f20, (int, char))

struct Rect_48eee0
{
    int l, t, r, b;

    void set(int l_, int t_, int r_, int b_)
    {
        l = l_;
        t = t_;
        r = r_;
        b = b_;
    }
};

struct View_48eee0
{
    char pad0[0x4d];
    char dirty;
    char pad4e[0x412];
    Rect_48eee0 rect;

    void FUN_48eee0(int l, int t, int r, int b);
};

// NONMATCHING: EXE copies the rect address to a second register (same class as FUN_51c000)
void View_48eee0::FUN_48eee0(int l, int t, int r, int b)
{
    rect.set(l, t, r, b);
    if (rect.r - rect.l > 0 && rect.b - rect.t > 0)
        dirty = 1;
}
KEEP_METHOD(void, View_48eee0, FUN_48eee0, (int, int, int, int))

int FUN_427700(int);

int FUN_49a190()
{
    if (FUN_427700(4))
        return 1;
    if (g_780258 == 5 || g_780258 == 2)
    {
        if (FUN_427700(0x8405))
            return 1;
    }
    else if (g_780258 == 6 || g_780258 == 4)
    {
        if (FUN_427700(0x889c))
            return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_49a190)

struct Host_516dc0
{
    unsigned int addr;
    char rest[0x48];
};
extern Host_516dc0 g_85afc0[];

struct Hosts_516dc0
{
    int count;

    unsigned int FUN_516dc0();
};

unsigned int Hosts_516dc0::FUN_516dc0()
{
    int i;
    union
    {
        unsigned int ip;
        unsigned char b[4];
    } a;
    for (i = 0; i < count; i++)
    {
        a.ip = g_85afc0[i].addr;
        if (a.b[0] != 10 && (a.b[0] != 0xc0 || a.b[1] != 0xa8) && a.b[0] != 0x7f)
            return a.ip;
    }
    for (i = 0; i < count; i++)
    {
        a.ip = g_85afc0[i].addr;
        if (a.b[0] != 0x7f)
            return a.ip;
    }
    return 0;
}
KEEP_METHOD(unsigned int, Hosts_516dc0, FUN_516dc0, ())

struct Key_43e790
{
    int a;
    int b;
    short id;
    int pad;
};

struct Info_43e790
{
    char pad0[0x54];
    float value;
    char pad58[0xc];
};

void FUN_43e570(Info_43e790 *out, Key_43e790 *key, int flags);
extern float g_599438;

int FUN_43e790(short id)
{
    Key_43e790 key;
    Info_43e790 info;
    key.a = 0;
    key.b = 0;
    key.id = id;
    FUN_43e570(&info, &key, -1);
    float v = info.value;
    return (int)(v * 0.25f + 0.0005f);
}
KEEP_FUNCTION(FUN_43e790)

struct Load_448850
{
    char pad0[0x14];
    int state;
    char pad18[0x30];
};
extern Load_448850 g_7c2800_load[];
extern int g_633558[];
void FUN_42e0d0(int, int);

int FUN_448850(int i)
{
    Load_448850 *e = &g_7c2800_load[i];
    switch (e->state)
    {
    case 0:
        FUN_42e0b0();
        e->state = 1;
    case 1:
        FUN_42e0d0(g_633558[i], i);
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_448850)

struct Slot_8037c8
{
    int id;
    char rest[0x58];
};
extern Slot_8037c8 g_8037c8_slots[];
extern int g_8037b4;
extern int g_804354;

Slot_8037c8 *FUN_46db10()
{
    int j;
    int k;
    Slot_8037c8 *e;
    j = g_804354;
    if (g_8037b4 >= 32)
        return 0;
    for (k = 0; k < 32; k++)
    {
        e = &g_8037c8_slots[j];
        j++;
        if (e->id == 0x19a)
        {
            g_804354 = j;
            g_8037b4++;
            return e;
        }
        if (j >= 32)
            j = 0;
    }
    return 0;
}
KEEP_FUNCTION(FUN_46db10)

struct List_48da80
{
    int pad0;
    int pad4;
    Node_48e200 *head;

    void FUN_48da80(Node_48e200 *n);
};

void List_48da80::FUN_48da80(Node_48e200 *n)
{
    Node_48e200 *p = head;
    n->next = 0;
    if (!p)
    {
        head = n;
        return;
    }
    while (p->next)
        p = p->next;
    p->next = n;
}
KEEP_METHOD(void, List_48da80, FUN_48da80, (Node_48e200 *))

struct Entry_495990
{
    int owner;
    char rest[0x40];
};
extern char g_5c1d6c[];

extern int g_67e6a4;
extern unsigned int g_67e6a8;
unsigned int FUN_4f1ba0(void *, void *);

int FUN_495990()
{
    Entry_495990 *e = (Entry_495990 *)FUN_4f1a90(g_5c1d6c, &g_836350);
    unsigned int n = FUN_4f1ba0(g_5c1d6c, &g_836350);
    unsigned int count = 0;
    unsigned int i;
    for (i = 0; i < n; i++)
    {
        if (e[i].owner == g_67e6a4)
            count++;
    }
    return g_67e6a8 < count;
}
KEEP_FUNCTION(FUN_495990)

struct Car_4b9980
{
    int id;
    char pad4[0x64];
    int key;
};
extern int g_8447fc[];
extern int g_8446fc;
extern int g_8428b8[];

void FUN_4b9980(Car_4b9980 *c)
{
    int idx = c->id - 8;
    int lap = FUN_44c940(c->key);
    int t;
    if (g_78026c != 0x13)
        lap--;
    t = g_8447fc[idx];
    g_8428b8[idx * 15 + lap] = t - g_8446fc;
    g_8446fc = t;
}
KEEP_FUNCTION(FUN_4b9980)

void List_4eda60::FUN_4ed080(Node_4ed020 *n)
{
    Node_4ed020 *p = head;
    n->next = 0;
    if (!p)
    {
        head = n;
        return;
    }
    while (p->next)
        p = p->next;
    p->next = n;
}
KEEP_METHOD(void, List_4eda60, FUN_4ed080, (Node_4ed020 *))

void List_4eda60::FUN_4ed250()
{
    do
    {
        if (--cur < 0)
            cur = count - 1;
    } while (!at(cur)->active);
    if (count > 1)
        FUN_4249f0(1);
}
KEEP_METHOD(void, List_4eda60, FUN_4ed250, ())


struct Gauge_4eef20
{
    float value;

    void FUN_4eee60(int, int);
    void FUN_4eef20(int dt);
};

void Gauge_4eef20::FUN_4eef20(int dt)
{
    if (FUN_4035f0()->FUN_564c90() == 1)
    {
        value -= dt * 32.0f;
        if (value < 0.0f)
            value = 0.0f;
        FUN_4eee60(0, 0);
    }
}
KEEP_METHOD(void, Gauge_4eef20, FUN_4eef20, (int))

struct Track_5072a0
{
    int a;
    int b;
    char pad8[0x10];
    int id;
    char pad1c[4];
};

struct Obj_5072a0
{
    char pad0[0xc];
    int active;
    int pad10;
    int index;

    void FUN_5072a0(Owner_58 *o);
};

// NONMATCHING: register allocation (EXE keeps the lists in edx and the offset in ebx)
void Obj_5072a0::FUN_5072a0(Owner_58 *o)
{
    Lists_58 *l = o->lists;
    active = 1;
    index = 0;
    while (l->list70)
    {
        Track_5072a0 *t = (Track_5072a0 *)l->list70 + index;
        if (t->id == -1)
            break;
        t->a = 0;
        t->b = 0;
        index++;
    }
}
KEEP_METHOD(void, Obj_5072a0, FUN_5072a0, (Owner_58 *))

void Obj_50afb0::FUN_510f70(Owner_58 *o)
{
    Lists_58 *l;
    g_85b350 = 0;
    l = o->lists;
    for (int i = 0; l->list78; i++)
    {
        Rec2c *r = &((Rec2c *)l->list78)[i];
        if (r->id == -1)
            break;
        FUN_5219b0(r, o->id);
    }
}
KEEP_METHOD(void, Obj_50afb0, FUN_510f70, (Owner_58 *))

void Obj_50afb0::FUN_511b00(Owner_58 *o)
{
    Lists_58 *l;
    g_85b350 = 0;
    l = o->lists;
    for (int i = 0; l->list7c; i++)
    {
        Rec2c *r = &((Rec2c *)l->list7c)[i];
        if (r->id == -1)
            break;
        FUN_5219b0(r, o->id);
    }
}
KEEP_METHOD(void, Obj_50afb0, FUN_511b00, (Owner_58 *))

void FUN_514880(const int *index, const Vec3_8577d8 *v, int second)
{
    Entry_8577d8 *e = &g_8577d8[*index];
    if (!second)
        e->a38 = *v;
    else
        e->a44 = *v;
}
KEEP_FUNCTION(FUN_514880)

struct Deletable_40e3b0
{
    virtual ~Deletable_40e3b0();
};
extern Deletable_40e3b0 *g_95b24c_obj;
extern Unknown_406630 *g_89bd54;
void FUN_42f290(int);

void FUN_40e3b0()
{
    int i;
    if (g_95b24c_obj)
        delete g_95b24c_obj;
    g_95b24c_obj = 0;
    for (i = 0; i < 12; i++)
        FUN_42f290(i);
    if (g_89bd54)
    {
        g_89bd54->Release();
        g_89bd54 = 0;
    }
}
KEEP_FUNCTION(FUN_40e3b0)

struct Scene_453d50
{
    char pad0[0xc];
    Node_453c60 *head;
};
extern Scene_453d50 *g_7d68ac_scene;

void Obj_453c60::FUN_453d50()
{
    if (g_7d68bf)
    {
        for (Node_453c60 *n = g_7d68ac_scene->head; n; n = n->next)
            n->v1();
        g_7d68bf = 0;
    }
    b4 = 0;
    g_7d68ac_scene = 0;
    FUN_456ce0();
}
KEEP_METHOD(void, Obj_453c60, FUN_453d50, ())

struct Entry_80fb20
{
    char pad0[0x10];
    unsigned char state;
    char pad11[0xb];
};
extern Entry_80fb20 *g_80fb20;
extern char g_80fb24;

void FUN_476550()
{
    int i;
    g_80fb20 = (Entry_80fb20 *)malloc((g_80fb04 + 1) * sizeof(Entry_80fb20));
    for (i = 0; i < g_80fb04 + 1; i++)
        g_80fb20[i].state = 0xff;
    g_80fb24 = 0;
}
KEEP_FUNCTION(FUN_476550)

void FUN_409f90(const D3DXMATRIX *m);
void FUN_40a250(void *);

struct Place_487be0
{
    int index;
    int pad[3];
    D3DXMATRIX m;
};

void FUN_487be0(void *where, Place_487be0 *p, int key)
{
    Obj_82f5f0 *o = &g_82f5f0[p->index];
    D3DXMATRIX *m = o->FUN_4f1ec0(key);
    if (m)
    {
        FUN_409f90(&p->m);
        FUN_40a220(m);
        FUN_40a250(where);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_487be0)

void List_48e490::FUN_48e440()
{
    Node_48da20 *n = head;
    while (n)
    {
        Node_48da20 *cur = n;
        cur->s10.FUN_465250();
        cur->sb0.FUN_465250();
        n = cur->next;
        delete cur;
    }
    head = 0;
}
KEEP_METHOD(void, List_48e490, FUN_48e440, ())

struct Scene_48ff00
{
    virtual void v0();
    virtual void v1(int);
    char pad4[3];
    char b7;
};
extern Scene_48ff00 *g_7d68ac_scene2;
void FUN_454220(char value);

void __stdcall FUN_48ff00(int v)
{
    g_7d68d8 = v;
    if (g_7d68ac_scene2)
    {
        if (g_7d68ac_scene2 != (Scene_48ff00 *)g_98a650 || !g_7d68ac_scene2->b7)
            FUN_454220(1);
        g_7d68ac_scene2->v1(0);
    }
    else
        FUN_454220(1);
}
KEEP_FUNCTION(FUN_48ff00)

struct Reader_491c50
{
    unsigned char *data;
    int pad4[2];
    int pos;

    void FUN_491c50(int *type, unsigned char *out);
    void FUN_491860(void *dst, int size);
};

// NONMATCHING: EXE shifts the byte with sar and loads the position into eax first
void Reader_491c50::FUN_491c50(int *type, unsigned char *out)
{
    unsigned char b = data[pos++];
    int n;
    *type = b & 0x3f;
    n = (b >> 6) + 1;
    *(int *)out = 0;
    for (; n; n--)
        *out++ = data[pos++];
}
KEEP_METHOD(void, Reader_491c50, FUN_491c50, (int *, unsigned char *))

struct Part_48c450b
{
    void FUN_48c450();
};
extern char g_84b0ea;

struct Menu_4c8d90
{
    char pad0[0x34];
    Part_48c450b s34;
    char pad35[0x93];
    Obj_51bc30 sc8;
    char padd0[0x1460];
    Obj_465250 s1530;
    char pad1531[0x9f];
    char b15d0;
    char pad15d1[3];
    Obj_465250 s15d4;

    void FUN_4c8d90();
};

void Menu_4c8d90::FUN_4c8d90()
{
    g_84b0ea = 0;
    s34.FUN_48c450();
    s1530.FUN_465250();
    sc8.FUN_51bc30();
    if (b15d0)
        s15d4.FUN_465250();
    b15d0 = 0;
    FUN_4c5110();
}
KEEP_METHOD(void, Menu_4c8d90, FUN_4c8d90, ())

int FUN_42c370(const char *);

struct Label_4edd50
{
    char pad0[0xc];
    int fc;
    int width;
    int pad14;
    int length;
    int pad1c;
    int f20;
    char text[0x63];
    char end;

    void FUN_4edd50(const char *s);
    void FUN_4edcf0(const char *s);
};

void Label_4edd50::FUN_4edd50(const char *s)
{
    FUN_42c360(0x100);
    width = FUN_42c370(s);
    length = strlen(s);
    strncpy(text, s, 100);
    end = 0;
}
KEEP_METHOD(void, Label_4edd50, FUN_4edd50, (const char *))

extern int g_84dd68[];

void FUN_4f2210()
{
    for (int i = 0; i < 63; i++)
    {
        if (g_84d978[i].a)
        {
            FUN_440cd0(&g_84d978[i].a);
            g_84dd68[i] = 0;
        }
        g_84d978[i].b = 2;
        g_84d978[i].c = 0;
        g_84d978[i].d = 4;
    }
}
KEEP_FUNCTION(FUN_4f2210)

struct Info_50a140
{
    char pad0[8];
    int state;
    char padc[0x4c];
    int *owner;
};

struct Car_50a140
{
    char pad0[0x80];
    Info_50a140 *info;
    char pad84[0x75dc];
    int ready;
};

struct Obj_50a140
{
    int pad0;
    Car_50a140 *car;
    int id;

    void FUN_509e50();
    void FUN_50a140();
};

void Obj_50a140::FUN_50a140()
{
    FUN_49a650();
    if (car && car->info && car->info->owner && car->ready && *car->info->owner == id
        && car->info->state > 1 && car->info->state < 5)
        FUN_509e50();
}
KEEP_METHOD(void, Obj_50a140, FUN_50a140, ())

struct Row_43d340
{
    char pad0[0x3e];
    short base;
};
extern Row_43d340 *g_780110[];

int __stdcall FUN_4493b0_o(float x);
short FUN_43d340(int row, int i)
{
    if (!g_780110[i])
        return 0;
    int v = FUN_4493b0_o(((float *)FUN_44bef0(i))[1] * 10430.378f);
    return g_780110[i][row].base + v;
}
KEEP_FUNCTION(FUN_43d340)

struct Masks_7d6770
{
    Mask16 a;
    Mask16 b;
    Mask16 c[8];
    Mask16 d[7];
};
extern Masks_7d6770 g_7d6770_all;

// NONMATCHING: EXE zeroes the first mask with a second zero register, interleaved with the second
void FUN_4535f0()
{
    int i;
    memset(g_7d6770_all.c, 0, sizeof(g_7d6770_all.c));
    for (i = 0; i < 4; i++)
    {
        ((int *)&g_7d6770_all.a)[i] = 0;
        ((int *)&g_7d6770_all.b)[i] = 0;
    }
    memset(g_7d6770_all.d, 0, sizeof(g_7d6770_all.d));
}
KEEP_FUNCTION(FUN_4535f0)

int FUN_4554e0();
int FUN_458af0();
int FUN_458b80();
int FUN_455530();

int FUN_45aa50()
{
    int r;
    if (!g_7df34c)
        return 1;
    if (!g_7df1ac)
        return 0;
    r = 0;
    if (FUN_4554e0() <= 0 && FUN_458af0() && FUN_458b80() && FUN_455530())
        r = 1;
    return r;
}
KEEP_FUNCTION(FUN_45aa50)

extern int g_82e7d8;
extern int g_82e7ec;
extern float g_82e7e0;
extern float g_82e7e8;
extern short g_82e7c4;
extern float g_62806c;
void FUN_486730();
int FUN_486ef0();

void FUN_4874a0()
{
    if (g_82e7d8)
    {
        FUN_486730();
        g_82e7ec = FUN_486ef0();
        g_82e7e0 += 1.0f;
        g_82e7c4 = (short)(int)g_82e7e0;
        g_82e7e8 = g_82e7e0 * (1.0f / 60.0f);
    }
}
KEEP_FUNCTION(FUN_4874a0)

struct Players_48d820
{
    char pad0[0x4b0];
    Singleton_4035f0 *players[8];
    int count;

    bool FUN_48d820(int id);
};

bool Players_48d820::FUN_48d820(int id)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (players[i]->FUN_564c90() == id)
            return true;
    }
    return false;
}
KEEP_METHOD(bool, Players_48d820, FUN_48d820, (int))

extern int g_8366ac;
extern int g_8366b0[4];
extern int g_67ee50;
void FUN_42deb0(int, int);

void FUN_4981a0()
{
    g_8366b0[0] = -1;
    g_8366b0[1] = -1;
    g_8366b0[2] = -1;
    g_8366b0[3] = -1;
    g_8366ac = 200;
    FUN_42deb0(0x42, 8);
    FUN_429920(0x42, 9);
    FUN_427700(0x80a6);
    g_67ee50 = 0;
}
KEEP_FUNCTION(FUN_4981a0)

struct Part_51c600
{
    void FUN_51c600();
};

struct Menu_4ca6f0
{
    char pad0[0x38];
    Obj_51bc30 s38;
    char pad40[0x110];
    Obj_465250 s150;
    char pad151[0x9f];
    Obj_465250 s1f0;
    char pad1f1[0x9f];
    Obj_465250 s290;
    char pad291[0xa2];
    char b333;
    char b334;
    char pad335[7];
    Part_51c600 s33c;
    char pad33d[0x2611f];
    Obj_465250 s2645c;

    void FUN_4ca6f0();
    void FUN_4cc3c0();
};

void Menu_4ca6f0::FUN_4ca6f0()
{
    s38.FUN_51bc30();
    s1f0.FUN_465250();
    s150.FUN_465250();
    s290.FUN_465250();
    s2645c.FUN_465250();
    s33c.FUN_51c600();
    b334 = 0;
}
KEEP_METHOD(void, Menu_4ca6f0, FUN_4ca6f0, ())

void Menu_4ca6f0::FUN_4cc3c0()
{
    s38.FUN_51bc30();
    s1f0.FUN_465250();
    s150.FUN_465250();
    s290.FUN_465250();
    s2645c.FUN_465250();
    s33c.FUN_51c600();
    b333 = 0;
}
KEEP_METHOD(void, Menu_4ca6f0, FUN_4cc3c0, ())

struct Menu_4cfb40
{
    char pad0[0x38];
    Obj_51bc30 s38;
    char pad40[0x110];
    Obj_465250 s150;
    char pad151[0x9f];
    Obj_465250 s1f0;
    char pad1f1[0x9f];
    Obj_465250 s290;
    char pad291[0x9f];
    Obj_465250 s330;
    char pad331[0xa3];
    char b3d4;
    char pad3d5[7];
    Part_51c600 s3dc;

    void FUN_4cfb40();
};

void Menu_4cfb40::FUN_4cfb40()
{
    s38.FUN_51bc30();
    s150.FUN_465250();
    s1f0.FUN_465250();
    s290.FUN_465250();
    s330.FUN_465250();
    s3dc.FUN_51c600();
    b3d4 = 0;
}
KEEP_METHOD(void, Menu_4cfb40, FUN_4cfb40, ())

extern int g_84ce94[];
extern int g_84ce7c[];
extern int g_84ce88[];

void FUN_4f0600(int i)
{
    int *p = &g_84ce94[i];
    if (*p)
        FUN_440cd0(p);
    *p = 0;
    g_84ce7c[i] = 0;
    g_84ce88[i] = 0;
    g_84d6c0[i] = 0;
}
KEEP_FUNCTION(FUN_4f0600)

struct Rec_406730
{
    char pad0[0x1c];
    unsigned int *flags;
    char pad20[0x1c];
};

struct Slot_406730
{
    char pad0[0xc];
    unsigned int count;
    char pad10[0x10];
    Rec_406730 **recs;
};

// NONMATCHING: EXE saves esi in the prologue and keeps the index there (as FUN_43d340)
int FUN_406730(unsigned int id, unsigned int mask, unsigned int bits)
{
    unsigned int lo;
    Slot_406730 *s;
    Rec_406730 *r;
    if (id != 0xffffffff)
    {
        lo = id & 0xffff;
        s = (Slot_406730 *)FUN_448810(id >> 16);
        if (lo < s->count)
        {
            r = &(*s->recs)[lo];
            *r->flags = (*r->flags & mask) | bits;
            return 1;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_406730)

struct Stream_423f40;

struct Ops_423f40
{
    int pad0[2];
    int (*read)(void *buf, int size, Stream_423f40 *s);
};

struct Vt_423f40
{
    char pad0[0x2c];
    Ops_423f40 *ops;
};

struct Stream_423f40
{
    int pad0;
    unsigned int pos;
    int consumed;
    int padc;
    unsigned int end;
};

struct Handle_423f40
{
    Stream_423f40 *s;
};

// NONMATCHING: EXE adds before loading the end field (scheduling)
int FUN_423f40(void *buf, int size, int count, Handle_423f40 *h)
{
    Stream_423f40 *s;
    int r;
    if (h)
    {
        s = h->s;
        if (((Vt_423f40 *)s)->ops->read)
        {
            r = ((Vt_423f40 *)s)->ops->read(buf, size * count, s);
            if (r > 0)
            {
                s->consumed += r;
                s->pos += r;
                if (s->pos > s->end)
                    s->end = s->pos;
            }
            return r;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_423f40)


struct Mode_444780
{
    virtual void v0();
    virtual char v1();
};

struct Game_444780
{
    char pad0[0x488];
    Mode_444780 *mode;
    char started;
    char pad48d[3];
    Mode_444780 *next;
    char queued;

    void FUN_4430b0();
    Mode_444780 *FUN_443eb0(int id);
    void FUN_441200(Mode_444780 *m);
    void FUN_444780(int id);
    void FUN_443fa0(int id);
    void FUN_4430b0b();
};

void Game_444780::FUN_444780(int id)
{
    FUN_4430b0();
    mode = FUN_443eb0(id);
    if (!mode->v1())
    {
        FUN_441200(mode);
        mode = 0;
    }
    else
        started = 1;
}
KEEP_METHOD(void, Game_444780, FUN_444780, (int))

struct Flags_7e16fc
{
    unsigned char flags;
    char rest[0x85b];
};
extern Flags_7e16fc g_7e16fc[];

struct Car_45abc0
{
    int id;
    char pad4[0xd];
    char b11;
    char pad12[0x322];
    char b334;
};
void FUN_45a5d0(Car_45abc0 *);
void FUN_4f6e40(Car_45abc0 *);
void FUN_4a4010(Car_45abc0 *);

int FUN_45abc0(Car_45abc0 *c)
{
    if (!(g_7e16fc[c->id - 8].flags & 1))
        return 0;
    FUN_45a5d0(c);
    if (c->b334 != c->b11)
        FUN_4f6e40(c);
    FUN_4a4010(c);
    return 1;
}
KEEP_FUNCTION(FUN_45abc0)

struct Text_48f280
{
    char pad0[0x4e];
    char text[0x402];
    int a;
    int pad454;
    int length;
    char pad45c[0x18];
    int b;
};

void FUN_48f280(Text_48f280 *t, const char *format, int a, int b, ...)
{
    va_list args;
    va_start(args, b);
    _vsnprintf(t->text, 0x400, format, args);
    t->length = strlen(t->text);
    t->a = a;
    t->b = b;
}
KEEP_FUNCTION(FUN_48f280)

struct Car_496460
{
    char pad0[0xc36];
    unsigned char rank;
    char pad[0x41d];
    int key;
};
int FUN_4579d0_r();


extern float g_84a268;
extern float g_84a270;

void FUN_4befe0(float limit, float reset)
{
    if (0.0001f > g_84a268 && g_84a268 > (-0.0001f))
    {
        g_84a270 += 1.0f;
        if (g_84a270 >= limit)
            g_84a270 = reset;
    }
}
KEEP_FUNCTION(FUN_4befe0)

struct Iface_4c63f0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};
extern char g_84aa00;

struct Menu_4c63f0
{
    char pad0[0x38];
    Obj_465250 s38;
    char pad39[0x48f];
    Obj_465250 s4c8;
    char pad4c9[0xa3];
    int f56c;
    char b570;
    char pad571[3];
    List_48e490 s574;
    char pad580[0x46c];
    Obj_465250 s9ec;
    char pad9ed[0x9f];
    char ba8c;
    char pada8d[3];
    int fa90;
    Iface_4c63f0 sa94;
    char pada98[0x12ac];
    List_4eda60 s1d44;
    char pad1d50[0x30];
    List_48e490 s1d80;
    char pad1d8c[0x471];
    char b21fd;

    void FUN_4ee6c0();
    void FUN_4c63f0();
};

void Menu_4c63f0::FUN_4c63f0()
{
    FUN_4ee6c0();
    s38.FUN_465250();
    ba8c = 0;
    s1d80.FUN_48e440();
    s1d44.FUN_4eda60();
    sa94.v4();
    g_84aa00 = 0;
    b21fd = 0;
}
KEEP_METHOD(void, Menu_4c63f0, FUN_4c63f0, ())

struct Panel_4dfa60
{
    char pad0[0x34];
    Inner_4ed3e0 s34;
    char pad35[0x3f];
    Iface_4c63f0 s74;
    char pad78[0x12ac];
    struct Sub_4dfa60
    {
        Inner_4ed3e0 list;
        char pad1[0x3b];
        Iface_4c63f0 view;
    } s1324;
    char pad1364[0x13ac];
    char b2710;
    char pad2711[7];
    char b2718;

    void FUN_4dfa60();
};

void Panel_4dfa60::FUN_4dfa60()
{
    if (!b2710)
    {
        s34.FUN_4ed3e0();
        s74.v2();
        s74.v3();
        if (b2718)
        {
            Panel_4dfa60::Sub_4dfa60 *p = &s1324;
            p->list.FUN_4ed3e0();
            p->view.v3();
        }
    }
}
KEEP_METHOD(void, Panel_4dfa60, FUN_4dfa60, ())

// NONMATCHING: register allocation (list pointer in eax in the EXE)
void Obj_50afb0::FUN_50edd0(Owner_58 *o)
{
    Lists_58 *l;
    g_85b350 = 0;
    l = o->lists;
    for (int i = 0; l->list74; i++)
    {
        Rec2c *r = &((Rec2c *)l->list74)[i];
        if (r->id == -1)
            break;
        if (i == 0)
            FUN_5219b0(r, o->id);
    }
}
KEEP_METHOD(void, Obj_50afb0, FUN_50edd0, (Owner_58 *))

char FUN_496460(Car_496460 *c)
{
    if (g_780258 == 4)
        return FUN_45a2b0(c->key) == FUN_4579d0_r() - 1 ? 1 : 0;
    return c->rank == FUN_4774a0() - 1 ? 1 : 0;
}

KEEP_FUNCTION(FUN_496460)

void List_48e200::FUN_48dc10(int beep)
{
    do
    {
        if (--cur < 0)
            cur = count - 1;
    } while (!at(cur)->active);
    if (beep)
        FUN_4249f0(1);
}
KEEP_METHOD(void, List_48e200, FUN_48dc10, (int))

// NONMATCHING: EXE stores immediate 1 twice and keeps the index in edi
void List_48e200::FUN_48dd50(int i)
{
    at(i)->active = 1;
    at(i)->ready = 1;
}
KEEP_METHOD(void, List_48e200, FUN_48dd50, (int))


struct Car_471480
{
    char pad0[0x1c4];
    float dist;
};

int FUN_471480(Car_471480 *a, Car_471480 *b, float k)
{
    float d = b->dist - a->dist;
    int r;
    if (1.1920929e-07f > d)
        return 0x7fff;
    r = (int)(k / d);
    if (g_780258 == 3 || g_780258 == 4)
        r -= 30;
    return r;
}
KEEP_FUNCTION(FUN_471480)

struct Table_65e9a0
{
    int v;
};
extern Table_65e9a0 g_65e9a0[];
extern Table_65e9a0 g_65e9d0[];

struct Fader_446120
{
    void FUN_446120(Table_65e9a0 *t, int n, int a, int b);
};

struct Menu_493640
{
    char pad0[0xa50];
    Obj_4461d0 sa50;
    char pada5c[8];
    Fader_446120 sa64;

    void FUN_493640();
};

void Menu_493640::FUN_493640()
{
    Table_65e9a0 *t;
    int n;
    if (sa50.FUN_4461c0() != 3)
    {
        t = g_65e9a0;
        n = 6;
    }
    else
    {
        t = g_65e9d0;
        n = 3;
    }
    sa64.FUN_446120(t, n, 0, 10);
}
KEEP_METHOD(void, Menu_493640, FUN_493640, ())

struct Screen_4e1260
{
    char pad0[0x38];
    int state;
    char pad3c[0x21c];
    Obj_465250 s258;
    char pad259[0x9f];
    Obj_465250 s2f8;
    char pad2f9[0x3007];
    Obj_465250 s3300;
    char pad3301[0x9f];
    Obj_465250 s33a0;
    char pad33a1[0x9f];
    Obj_465250 s3440;
    char pad3441[0x9f];
    Obj_465250 s34e0;

    void FUN_4e1260();
};

void Screen_4e1260::FUN_4e1260()
{
    s258.FUN_465250();
    s2f8.FUN_465250();
    state = 5;
    s3300.FUN_465250();
    s33a0.FUN_465250();
    s3440.FUN_465250();
    s34e0.FUN_465250();
}
KEEP_METHOD(void, Screen_4e1260, FUN_4e1260, ())

// NONMATCHING: EXE stores immediate 1 twice and keeps the index in edi (as FUN_48dd50)
void List_4eda60::FUN_4ed390(int i)
{
    at(i)->active = 1;
    at(i)->ready = 1;
}
KEEP_METHOD(void, List_4eda60, FUN_4ed390, (int))

struct Bits_8504c0
{
    unsigned int lo : 12;
    unsigned int player : 5;
    unsigned int hi : 15;
};

struct Record_8504c0
{
    int a;
    int b;
    Bits_8504c0 bits;
    int c;
};
extern Record_8504c0 g_8504c0_rec[][5][10];
extern int g_7c23fc;

void FUN_4f3a80(int x, int y, int z, Record_8504c0 rec)
{
    rec.bits.player = g_7c23fc;
    g_8504c0_rec[x][y][z] = rec;
}
KEEP_FUNCTION(FUN_4f3a80)

extern int g_7d3074[13];

void FUN_44ba00()
{
    int i;
    for (i = 0; i < 13; i++)
        g_7d3074[i] = 0;
    g_7d3074[6] = 1000;
}
KEEP_FUNCTION(FUN_44ba00)

struct Timer_4ab960
{
    char pad0[0x54];
    unsigned int pad_bit : 1;
    unsigned int blink : 1;
    unsigned int rest : 30;
    char pad58[0x78];
    int active;
    int count;
};

void FUN_4ab960(Timer_4ab960 *t)
{
    if (t->active)
    {
        if (--t->count <= 0)
            FUN_4401d0(FUN_440b80());
        else if ((float)t->count <= 120.4f)
            t->blink = t->count;
    }
}
KEEP_FUNCTION(FUN_4ab960)

extern int g_68479c;
int FUN_428320(int, int, int);

void FUN_4af090()
{
    FUN_40ec60(-1);
    *FUN_440a60(4, 0) = 0.0f;
    if (FUN_4532e0() == 1)
        g_68479c = FUN_428320(0x200000, 0, 1);
    else
        g_68479c = FUN_428320(0x210000, 0, 1);
}
KEEP_FUNCTION(FUN_4af090)

struct Anim_4659f0
{
    void FUN_4659f0();
    char pad[0xa0];
};

struct Anims_4fc7b0
{
    char pad0[0x5828];
    Anim_4659f0 a[15];
    Anim_4659f0 b[31];
    Anim_4659f0 c;

    void FUN_4fc7b0();
};

void Anims_4fc7b0::FUN_4fc7b0()
{
    int i;
    for (i = 0; i < 15; i++)
        a[i].FUN_4659f0();
    for (i = 0; i < 31; i++)
        b[i].FUN_4659f0();
    c.FUN_4659f0();
}
KEEP_METHOD(void, Anims_4fc7b0, FUN_4fc7b0, ())

struct C_624ad8
{
    virtual ~C_624ad8();
    virtual void v1() = 0;
    virtual void v2() = 0;
    virtual char v3(int) = 0;

    char b4;
    char pad5[7];
    Unknown_406630 *fc;
};

static inline char V3_624ad8(C_624ad8 *c)
{
    return c->v3(0);
}

inline C_624ad8::~C_624ad8()
{
    if (g_8606e8 && fc && V3_624ad8(this))
    {
        fc->Release();
        fc = 0;
    }
    b4 = 0;
}

// Instantiates the vtable (and with it the deleting destructor) like the
// original constructor did.
struct C_624ad8_impl : C_624ad8
{
    void v1();
    void v2();
    char v3(int);
};

C_624ad8 *matching_new_624ad8()
{
    return new C_624ad8_impl;
}

struct Game_443060
{
    char pad0[0x218];
    int mode;
    char pad21c[0x268];
    int f484;
    char pad488[4];
    char b48c;
    char pad48d[7];
    char b494;
    char pad495[0x83];
    int busy;

    char FUN_443060();
};

char Game_443060::FUN_443060()
{
    if (mode == 2)
    {
        if (busy > 0 || b48c || b494 || f484 > 0)
            return 1;
        return 0;
    }
    if (busy > 0 || b48c || b494)
        return 1;
    return 0;
}
KEEP_METHOD(char, Game_443060, FUN_443060, ())

extern int g_7d306c[2];
extern int g_7d2e64[2];
extern int g_7d2e70[2];

void FUN_44c3d0()
{
    int i;
    for (i = 0; i < 2; i++)
    {
        if (g_7d306c[i])
            FUN_440cd0(&g_7d306c[i]);
    }
    for (i = 0; i < 2; i++)
    {
        g_7d306c[i] = 0;
        g_7d2e64[i] = 0;
        g_7d2e70[i] = 0;
    }
}
KEEP_FUNCTION(FUN_44c3d0)

struct Font_6a55c8
{
    char pad0[0x7e];
    unsigned short last;
};
extern Font_6a55c8 *g_6a55c8;

int FUN_44ddc0(int type, unsigned short code)
{
    int r = -1;
    unsigned short n;
    if (type != 0x1c)
    {
        if (type == 0x3a)
        {
            n = g_6a55c8->last + 1;
            if (code >= (unsigned short)(n - 0x23e) && code <= (unsigned short)(n - 0x60))
                r = 0x4fb;
        }
    }
    else if (code >= 0x60 && code <= 0x23e)
        r = 0x4fb;
    return r;
}
KEEP_FUNCTION(FUN_44ddc0)

struct Course_4554e0
{
    char pad0[0x17];
    unsigned char count;
    unsigned char ids[1];
};
extern Course_4554e0 *g_7f1930_course;

// NONMATCHING: register choice (EXE schedules the store before the count load)
int FUN_4554e0()
{
    Course_4554e0 *c;
    int n;
    int count;
    int i;
    if (g_7df108)
        return 0;
    c = g_7f1930_course;
    g_7f1888->b29 = 1;
    count = c->count;
    n = count;
    unsigned char *id = c->ids;
    for (i = count; i > 0; i--, id++)
    {
        if (((Obj_7f1888 *)FUN_42e030(*id))->b29 == 1)
            n--;
    }
    return n;
}
KEEP_FUNCTION(FUN_4554e0)

extern char g_655b59;
extern char g_830364;
extern char g_830374;
extern char g_83036d;
extern char g_83036c;
void FUN_455730();

void FUN_48b2a0()
{
    FUN_428600();
    FUN_44fd00();
    FUN_42ebf0();
    FUN_44fcc0(0);
    FUN_4489c0();
    FUN_42dfd0();
    FUN_429a10();
    FUN_43f940(1);
    g_83036c = g_83036d = g_830374 = g_830364 = g_655b59 = -1;
    FUN_455730();
}
KEEP_FUNCTION(FUN_48b2a0)

struct Global_98a708b
{
    void FUN_436fc0(int, int, int, int, int, int, int, int, int);
};
extern Global_98a708b g_98a708_b;

struct Race_493fc0
{
    char pad0[0x14];
    int limit;
    char pad18[0x13d2c];
    int time;
    char pad13d48[0x9ddc];
    int r[7];

    void FUN_493fc0(int a);
};

void Race_493fc0::FUN_493fc0(int a)
{
    if (time > limit)
        g_98a708_b.FUN_436fc0(r[0], r[1], r[2], r[3], r[4], r[5], r[6], time, a);
}
KEEP_METHOD(void, Race_493fc0, FUN_493fc0, (int))

struct Sprite_465860
{
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Menu_4dda40
{
    char pad0[0x2cc];
    Sprite_465860 s;

    void FUN_4dda40(int v);
};

void Menu_4dda40::FUN_4dda40(int v)
{
    s.FUN_465250();
    s.FUN_465860(0x440072, v + 1, v + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
    FUN_4249f0(1);
}
KEEP_METHOD(void, Menu_4dda40, FUN_4dda40, (int))

struct Menu_4dda90
{
    char pad0[0x36c];
    Sprite_465860 s;

    void FUN_4dda90(int v);
};

void Menu_4dda90::FUN_4dda90(int v)
{
    s.FUN_465250();
    s.FUN_465860(0x440074, v + 1, v + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
    FUN_4249f0(1);
}
KEEP_METHOD(void, Menu_4dda90, FUN_4dda90, (int))

struct Menu_4ddae0
{
    char pad0[0x40c];
    Sprite_465860 s;

    void FUN_4ddae0(int v);
};

void Menu_4ddae0::FUN_4ddae0(int v)
{
    s.FUN_465250();
    s.FUN_465860(0x440071, v + 1, v + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
    FUN_4249f0(1);
}
KEEP_METHOD(void, Menu_4ddae0, FUN_4ddae0, (int))

struct Lobby_442e70
{
    char pad0[0xc];
    int cars[128];
    char pad20c[0x78];
    Singleton_4035f0 *players[8];
    char pad2a4[0x1e0];
    int count;

    void FUN_442e70();
    int FUN_443040();
};

void Lobby_442e70::FUN_442e70()
{
    int i;
    int id;
    for (i = 0; i < 128; i++)
        cars[i] = 0x53;
    for (i = 0; i < count; i++)
    {
        id = players[i]->FUN_564c90();
        if (id != 4 && id != 10 && id != 0x15)
            cars[i] = id;
    }
}
KEEP_METHOD(void, Lobby_442e70, FUN_442e70, ())

void Game_444780::FUN_443fa0(int id)
{
    Mode_444780 *m;
    FUN_4430b0();
    m = FUN_443eb0(id);
    if (m)
    {
        mode = m;
        if (!mode->v1())
        {
            FUN_441200(mode);
            mode = 0;
        }
        else
            started = 1;
    }
}
KEEP_METHOD(void, Game_444780, FUN_443fa0, (int))

int FUN_45c7e0(int);

short FUN_45dfb0(int x)
{
    switch (FUN_45c7e0(x))
    {
    case 0:
        return x + 0x8443;
    case 1:
        return x + 0x844f;
    case 2:
        return x + 0x8458;
    case 3:
        return x + 0x845d;
    }
    return 0x8443;
}
KEEP_FUNCTION(FUN_45dfb0)

short FUN_45e000(int x)
{
    switch (FUN_45c7e0(x))
    {
    case 0:
        return x + 0x841a;
    case 1:
        return x + 0x8426;
    case 2:
        return x + 0x842f;
    case 3:
        return x + 0x8434;
    }
    return 0x841a;
}
KEEP_FUNCTION(FUN_45e000)

extern int g_8446c8;
extern int g_842c14;

void FUN_4b9c80(int on)
{
    if (g_8446c8 == 1)
    {
        if (!on)
        {
            FUN_4285a0(g_842c14);
            g_8446c8 = 0;
        }
    }
    else if (on == 1)
    {
        g_842c14 = FUN_428320(0x2d0000, 9, 3);
        g_8446c8 = 1;
    }
}
KEEP_FUNCTION(FUN_4b9c80)

struct Screen_4d6e50
{
    char pad0[0x9b8];
    char b9b8;
    char pad9b9[3];
    Iface_4c63f0 s9bc;
    char pad9c0[0x12ac];
    List_4eda60 s1c6c;
    char pad1c78[0xf4];
    int f1d6c;
    int f1d70;
    int pad1d74;
    int f1d78;

    void FUN_4d6e50();
};

void Screen_4d6e50::FUN_4d6e50()
{
    if (f1d70 != -1)
    {
        f1d6c = f1d70;
        FUN_404030(f1d78);
    }
    f1d70 = -1;
    s1c6c.FUN_4eda60();
    s9bc.v4();
    b9b8 = 1;
}
KEEP_METHOD(void, Screen_4d6e50, FUN_4d6e50, ())

struct Options_84bd08
{
    short a;
    char b2;
    char b3;
    char b4;
    char b5;
    char b6;
    char b7;
    char b8;
    char b9;
    char ba;
    char bb;
    short c;
};
extern Options_84bd08 g_84bd08_opts;

void FUN_4ef800()
{
    g_84bd08_opts.a = 0;
    g_84bd08_opts.b2 = 3;
    g_84bd08_opts.b3 = 5;
    g_84bd08_opts.b4 = 0x14;
    g_84bd08_opts.b5 = 0xf;
    g_84bd08_opts.b6 = 5;
    g_84bd08_opts.b7 = 5;
    g_84bd08_opts.b8 = 5;
    g_84bd08_opts.b9 = 5;
    g_84bd08_opts.ba = 0x50;
    g_84bd08_opts.bb = 0;
    g_84bd08_opts.c = -1;
}

void FUN_4f21c0(int i)
{
    if (g_84d978[i].a)
    {
        FUN_440cd0(&g_84d978[i].a);
        g_84dd68[i] = 0;
    }
    g_84d978[i].b = 2;
    g_84d978[i].c = 0;
    g_84d978[i].d = 4;
}
KEEP_FUNCTION(FUN_4f21c0)

struct Pad_4f4740
{
    char pad0[0x4b];
    char held;
    char pad4c[0x3c];
};

struct Input_4f4740
{
    char pad0[8];
    int dir;
    int speed;
    char pad10[8];
    int count;
    Pad_4f4740 pads[1];

    void FUN_4f4740(int v);
};

void Input_4f4740::FUN_4f4740(int v)
{
    int i;
    int s;
    dir = v & 0xf;
    s = v & 0x60;
    if (s)
        speed = (s >> 5) - 1;
    for (i = 0; i < count; i++)
        ((Pad_4f4740 *)this)[i].held = (v & (0x10 << i)) != 0;
}
KEEP_METHOD(void, Input_4f4740, FUN_4f4740, (int))

int FUN_4066d0(unsigned int, int);

void FUN_514830(const int *index, int id, int v)
{
    Entry_8577d8 *e = &g_8577d8[*index];
    if (!((e->a14 ^ id) & 0xffff0000))
    {
        e->a14 = e->a10;
        e->a10 = id;
        e->a4 = v;
        e->a8 = v;
    }
    if (id != -1)
    {
        FUN_4066d0(id, 2);
        FUN_4103f0(id, 1);
    }
}
KEEP_FUNCTION(FUN_514830)

extern Entry_899b98 g_89a138[][2];
extern Entry_899b98 g_899d78[][2];

Entry_899b98 *FUN_4082b0(int a, int kind, int b)
{
    if (!kind)
        return &g_899b98[a + b];
    if (kind == 1)
        return &g_89a138[a][b];
    return &g_899d78[a][b];
}
KEEP_FUNCTION(FUN_4082b0)

struct Item_44f8b0
{
    int pad0;
    int state;
    int pad8[2];
    const char *name;
    int pad14;
    int d;
    int c;
    int compressed;
    int a;
    int b;
    int arg;
};
Item_44f8b0 *FUN_44f8b0(const char *name);
Item_44f8b0 *FUN_44f920();

// NONMATCHING: block order: the EXE places the early return before the copy
void FUN_44fd20(FileRequest *r)
{
    Item_44f8b0 *it;
    if (FUN_44f8b0(r->name))
        return;
    it = FUN_44f920();
    if (it == 0)
        return;
    {
        it->state = 0;
        it->name = r->name;
        it->a = r->a;
        it->b = r->b;
        it->arg = r->arg;
        it->d = r->d;
        it->c = r->c;
        it->compressed = r->compressed;
    }
}
KEEP_FUNCTION(FUN_44fd20)

extern int g_842038;
extern int g_842040;
extern int g_84203c;
void FUN_4056d0(int, int, int, int);

void FUN_405360(int, int, int, int, int, int);

void FUN_4ad410(int model)
{
    if (g_842038)
    {
        if (g_842040)
            FUN_4056d0(model, g_84203c, 0, -1);
        else
            FUN_405360(model, 1, 0, 0, -1, 0);
    }
    else
        FUN_405360(model, 0, 0, 0, -1, 0);
}

struct Event_4bf510
{
    char pad0[8];
    unsigned char state : 2;
    unsigned char rest : 6;
};

// NONMATCHING: EXE clears the bits with a memory and (3052 loads, ands, stores)
void FUN_4bf510(Event_4bf510 *e)
{
    g_84a320.FUN_447090();
    FUN_401030(0);
    if (e->state == 3)
    {
        FUN_4401d0(0x17f);
        FUN_42dfb0(0x2f);
        FUN_4299c0(0x2f);
        FUN_42dfb0(0x15);
        FUN_43f8c0(0x20);
        e->state = 0;
    }
}
KEEP_FUNCTION(FUN_4bf510)

struct Info_4f0bd0
{
    int words[10];
};

struct Entry_84cea0
{
    Info_4f0bd0 info;
    int active;
    int k;
    int time;
};
extern Entry_84cea0 g_84cea0[];
extern Entry_84cea0 g_84d6d8[];

void FUN_4f0bd0(int i, int k, const Info_4f0bd0 *info)
{
    int j = i - 0x134;
    FUN_440110(i, k);
    g_84cea0[j].active = 1;
    g_84cea0[j].info = *info;
    g_84cea0[j].k = k;
    g_84cea0[j].time = g_84d8f0;
}
KEEP_FUNCTION(FUN_4f0bd0)

void FUN_4f0cb0(int i, int k, const Info_4f0bd0 *info)
{
    int j = i - 0x15c;
    FUN_440110(i, k);
    g_84d6d8[j].active = 1;
    g_84d6d8[j].info = *info;
    g_84d6d8[j].k = k;
    g_84d6d8[j].time = g_84d8f0;
}
KEEP_FUNCTION(FUN_4f0cb0)

struct Pad_4f46a0
{
    char pad0[0x48];
    short id;
    char pad4a[0x3e];
};

struct Pads_4f46a0
{
    short code;

    void FUN_4f46a0(int code);
};

struct Scene_4f46a0
{
    char pad0[0x14];
    int count;
    int items[1];
};
extern Scene_4f46a0 *g_7d68ac_list;
int __cdecl FUN_4f4680(const void *, const void *);

void Pads_4f46a0::FUN_4f46a0(int c)
{
    Pad_4f46a0 *p = (Pad_4f46a0 *)this;
    int base;
    code = c;
    base = c & 0xfffc;
    p[1].id = base | 1;
    p[0].id = base;
    p[2].id = base | 2;
    p[3].id = base | 3;
    qsort(g_7d68ac_list->items, g_7d68ac_list->count, 4, FUN_4f4680);
}
KEEP_METHOD(void, Pads_4f46a0, FUN_4f46a0, (int))

struct Obj_4fe360
{
    char pad0[0x57fc];
    int score;
    char pad5800[0x1e24];
    float timer;
    int active;

    void FUN_4fe360();
};
void FUN_4bc990(int, int, int, const char *);

void Obj_4fe360::FUN_4fe360()
{
    char text[12];
    if (active && timer > 1.0f)
    {
        sprintf(text, "%4d", score);
        FUN_4bc990(10, 300, 0xe0, text);
    }
}
KEEP_METHOD(void, Obj_4fe360, FUN_4fe360, ())

extern int g_850b34;
extern int g_850b38;
extern char g_850b2c;
extern int g_850b30;

struct Reader_5156a0
{
    unsigned char *data;
    unsigned int size;
    int pad8;
    unsigned int pos;

    void FUN_491860(void *dst, int size);
};

char FUN_5156a0(Reader_5156a0 *r)
{
    unsigned char kind;
    unsigned int n;
    r->FUN_491860(&kind, 1);
    n = r->size - r->pos;
    r->FUN_491860(g_850b1c, n);
    g_850b34 = n >> 5;
    g_850b38 = n >> 5;
    g_850b2c = 1;
    g_850b30 = kind;
    return 1;
}
KEEP_FUNCTION(FUN_5156a0)

struct Writer_431c10
{
    void FUN_523cd0(int);
    void FUN_5236e0(const void *data, int bits);
    void FUN_431c10(const char *s, unsigned int max);
};

// NONMATCHING: register allocation (EXE keeps this in esi and saves ebx inside the loop path)
void Writer_431c10::FUN_431c10(const char *s, unsigned int max)
{
    char zero;
    unsigned int n = 0;
    FUN_523cd0(16);
    if (*s)
    {
        do
        {
            if (n >= max)
                break;
            n++;
        } while (s[n]);
    }
    FUN_5236e0(s, n * 8);
    zero = 0;
    FUN_5236e0(&zero, 8);
}
KEEP_METHOD(void, Writer_431c10, FUN_431c10, (const char *, unsigned int))

struct Session_435e20;
struct Node_435cf0
{
    ~Node_435cf0();
};
struct Owner_435e20
{
    char pad0[0xac];
    Node_435cf0 *node;
};
struct Global_435e20
{
    void FUN_453c40();
};
extern Global_435e20 g_98a650_g;
extern Global_435e20 *g_7d68ac_g;
extern Global_435e20 *g_7d68b0;

// NONMATCHING: register choice for the session address and the zero
void __stdcall FUN_435e20(void *p)
{
    Owner_435e20 *o = (Owner_435e20 *)p;
    Node_435cf0 *n;
    g_98a650_g.FUN_453c40();
    if (g_7d68ac_g == &g_98a650_g)
        g_7d68ac_g = 0;
    if (g_7d68b0 == &g_98a650_g)
        g_7d68b0 = 0;
    n = o->node;
    if (n)
        delete n;
}
KEEP_FUNCTION(FUN_435e20)

int FUN_455420()
{
    int count = 0;
    int i;
    if (g_7df108)
        return 0;
    for (i = 0; i < g_7df10a; i++)
    {
        unsigned char *e = (unsigned char *)FUN_42e030(i);
        if (e[0x15] == g_7df10b && e[0x16] != g_7df10b)
            count++;
    }
    return count;
}
KEEP_FUNCTION(FUN_455420)

int FUN_47f140(int i)
{
    Entry_80fb48 *e = &g_80fb48[i];
    Tag_47f1a0 *t = e->tag;
    int r = 2;
    if (!t)
        return 0;
    if (t->magic != 0x544f4851)
        return 0;
    if (t->w24 != 0x132)
        return 0;
    if (e->fa0)
        return 3;
    if (!e->f94)
        r = 1;
    return r;
}
KEEP_FUNCTION(FUN_47f140)

extern int g_65d008;
extern char g_65d00c[0x1000];
extern int g_65e00c;
extern int g_65e010;

char FUN_492690(int a, const char *text, int id, int b)
{
    g_65d008 = id;
    strncpy(g_65d00c, text, 0x1000);
    g_65e00c = a;
    if (id != -1)
    {
        g_65d008 = id;
        g_65e010 = b;
    }
    else
        g_65e010 = b;
    return 1;
}
KEEP_FUNCTION(FUN_492690)

extern char g_7d68d2;

struct Scene_4411a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();

    void FUN_453c40();
    void FUN_454200();
};
extern Scene_4411a0 *g_7d68ac_scene3;

struct Node_490530
{
    void FUN_490530(int);
};
extern Node_490530 g_830bec_n;

void FUN_4411a0()
{
    if (g_7d68d2 && !g_7d68bf)
    {
        if (g_7d68ac_scene3)
        {
            g_7d68ac_scene3->FUN_453c40();
            g_830bec_n.FUN_490530(0);
            g_7d68ac_scene3->FUN_454200();
            g_7d68ac_scene3->v6();
        }
        if (!FUN_454240())
            g_7d68d2 = 0;
    }
}
KEEP_FUNCTION(FUN_4411a0)

// NONMATCHING: register allocation (total in edi, owner in ebp)
int FUN_4e9fd0(int k, int a, Global_7c23e0 *g)
{
    unsigned int n;
    unsigned int i;
    int total = 0;
    if (!g)
        g = &g_7c23e0;
    n = g_5ce954[k];
    for (i = 0; i < n; i++)
    {
        int r = g->FUN_4e9de0(a, i);
        if (r != 7)
            total += r + 1;
    }
    return total;
}

struct Entry_7457c8
{
    int offset;
    int size;
};
extern Entry_7457c8 g_7457c8[];

// NONMATCHING: eax/edx swapped (register allocation)
char FUN_416870(int id, void *dst, int size)
{
    Obj_8a8c7c *o = g_8a8c7c;
    char *src = o->data;
    int offset;
    if (src)
    {
        offset = g_7457c8[id].offset;
        if (offset >= 0)
        {
            if (offset + size > o->size)
                size = o->size - offset;
            memcpy(dst, src + offset, size);
            return 1;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_416870)

struct Preset_9560d0
{
    int words[7];
};
extern Preset_9560d0 g_624238;
extern Preset_9560d0 g_624258[];
extern Preset_9560d0 g_9560d0;
extern Preset_9560d0 g_9560f0;
char FUN_48b1c0();

// NONMATCHING: EXE reloads the preset address for the second copy (3052 reuses edi)
void FUN_4279c0()
{
    const Preset_9560d0 *p;
    if (g_78026c == 13 || g_78026c == 16)
    {
        char c = FUN_48b1c0();
        if (c < 0 || c > 2)
            c = 1;
        p = &g_624258[c];
    }
    else
        p = &g_624238;
    g_9560d0 = *p;
    g_9560f0 = g_9560d0;
}
KEEP_FUNCTION(FUN_4279c0)

void FUN_42eb30(Load_448850 *);
void FUN_40aaf0(Load_448850 *);

void FUN_4489f0()
{
    int i;
    for (i = 0; i < 547; i++)
    {
        if (i != 0 && g_7c2800_load[i].state != 7)
        {
            if (strstr((const char *)g_633558[i], "smt.gz"))
                FUN_42eb30(&g_7c2800_load[i]);
            else
                FUN_40aaf0(&g_7c2800_load[i]);
        }
    }
}
KEEP_FUNCTION(FUN_4489f0)

struct Global_4540a0
{
    void FUN_435d60();
};
extern Global_4540a0 g_98a650_h;
struct Global_98ab00
{
    void FUN_438af0(const char *, int);
};
extern Global_98ab00 g_98ab00;
extern char g_830c40;
extern char g_830c38;
extern char g_830c10[16];
extern char g_830c20[16];

void FUN_4540a0(const char *name, int a)
{
    g_98a650_h.FUN_435d60();
    g_830c40 = 1;
    g_830c38 = 1;
    strcpy(g_830c10, name);
    strcpy(g_830c20, name);
    g_98ab00.FUN_438af0(name, a);
}
KEEP_FUNCTION(FUN_4540a0)

struct Ghost_7f9224
{
    int magic;
    char pad4[0xf4];
    unsigned int count;
    char rest[0x9cac - 0xfc];
};
extern Ghost_7f9224 *g_7f9224_g;
extern unsigned int g_7f91e4[];

// NONMATCHING: block order: the EXE places the return 0 right after the magic check (as FUN_47f140)
int FUN_466250(int i)
{
    int r = 2;
    unsigned int n;
    if (i >= 3)
        return 0;
    if (!g_7f9224_g || g_7f9224_g[i].magic != 0x544f484e)
        return 0;
    n = g_7f91e4[i];
    if (!n)
        return 1;
    if (n >= g_7f9224_g[i].count)
        r = 3;
    return r;
}
KEEP_FUNCTION(FUN_466250)

struct Node_482920
{
    void *data;
    Node_482920 *next;
    int owned;

    ~Node_482920()
    {
        if (data)
        {
            if (owned)
                operator delete(data);
            data = 0;
        }
    }
};

struct List_482920
{
    char pad0[0xc];
    Node_482920 *head;
    int count;

    void FUN_482920();
};

void List_482920::FUN_482920()
{
    while (head)
    {
        Node_482920 *next = head->next;
        delete head;
        head = next;
    }
    count = 0;
}
KEEP_METHOD(void, List_482920, FUN_482920, ())

struct Job_82f268
{
    int arg;
    int wait;
    int pad8;
    int state;
};
extern Job_82f268 g_82f268[8];
extern int g_82f2ec;
extern int g_82f2e8;

// NONMATCHING: EXE computes the job address in eax and copies it to esi
void FUN_4881c0()
{
    if (g_82f2ec != g_82f2e8)
    {
        Job_82f268 *j = &g_82f268[g_82f2ec];
        if (j->state == 1)
        {
            FUN_424940(j->arg);
            j->state = 2;
        }
        else if (--j->wait == 0)
        {
            if (++g_82f2ec >= 8)
                g_82f2ec = 0;
        }
    }
}
KEEP_FUNCTION(FUN_4881c0)

extern int g_635f34;
extern int g_635f38;
void FUN_44da00(int, int);
void FUN_49b450(int value);
void FUN_43f870(char value);

struct Singleton_49e380
{
    void FUN_442c20();
};
Singleton_49e380 *FUN_4035f0_c();

void FUN_49e380()
{
    FUN_440d90();
    g_635f34 = 0x42;
    g_635f38 = 0x4d;
    FUN_44da00(1, 0);
    FUN_49b450(0);
    FUN_440110(0x196, 0x51);
    FUN_4035f0_c()->FUN_442c20();
    FUN_43f870(1);
    FUN_4518c0();
}
KEEP_FUNCTION(FUN_49e380)

extern char g_5c62e0[0x5b];

// NONMATCHING: loop layout of the table search (EXE shares the store path)
void FUN_4b1f40(char *dst, const char *src, unsigned int n)
{
    unsigned int i;
    unsigned int j;
    for (i = 0; i < n; i++)
    {
        char c = src[i];
        char out;
        if (!c)
        {
            dst[i] = 0;
            return;
        }
        out = '-';
        for (j = 0; j < 0x5b; j++)
        {
            if (c == g_5c62e0[j])
            {
                out = c;
                break;
            }
        }
        dst[i] = out;
    }
}
KEEP_FUNCTION(FUN_4b1f40)

struct Menu_4c6050
{
    char pad0[0x34];
    Obj_51bc30 s34;
    char pad3c[0x110];
    Sprite_465860 s14c;
    char pad14d[0x9f];
    char b1ec;

    void FUN_4c6050();
};

void Menu_4c6050::FUN_4c6050()
{
    s34.FUN_51bc30();
    s14c.FUN_465250();
    s14c.FUN_465860(0x4400df, 0xe, 0, 4, 3, 0, 0, 1.0f, 1.0f, -1.0f, 0);
    s14c.FUN_465970();
    b1ec = 1;
}
KEEP_METHOD(void, Menu_4c6050, FUN_4c6050, ())

struct Menu_4c6390
{
    char pad0[0xa94];
    Iface_4c63f0 sa94;
    char pada98[0x12ac];
    Inner_4ed3e0 s1d44;
    char pad1d45[0x3b];
    Inner_48dda0 s1d80;
    char pad1d81[0x477];
    int state;

    void FUN_4ee090();
    void FUN_4c6390();
};

void Menu_4c6390::FUN_4c6390()
{
    switch (state)
    {
    case 1:
        s1d80.FUN_48dda0();
        FUN_4ee090();
        break;
    case 3:
        s1d80.FUN_48dda0();
        FUN_4ee090();
        s1d44.FUN_4ed3e0();
        sa94.v3();
        break;
    }
}
KEEP_METHOD(void, Menu_4c6390, FUN_4c6390, ())

struct Board_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(int, int, int);
};

struct Menu_4cc330
{
    char pad0[0x33c];
    Board_51e140 board;
    char pad33d[0x27c53];
    int count;

    void FUN_4cc330();
};

void Menu_4cc330::FUN_4cc330()
{
    int i;
    for (i = 0; i < count; i++)
        board.FUN_51e140(1, i, 0, 0, 0, 0, 1, i, 0, 1, 1, count);
    board.FUN_51f280(0, 0, 1);
}
KEEP_METHOD(void, Menu_4cc330, FUN_4cc330, ())

struct Vec3_520bd0
{
    float x, y, z;
};
void FUN_40a7d0(Vec3_520bd0 *out, const Vec3_520bd0 *v);
void FUN_40a820_b(Vec3_520bd0 *out, const Vec3_520bd0 *v);

struct Model_520bd0
{
    char pad0[0xc];
    int alt;

    void FUN_5209a0(Vec3_520bd0 *, Vec3_520bd0 *);
    void FUN_520bd0(Vec3_520bd0 *pos, Vec3_520bd0 *dir);
};

// NONMATCHING: EXE pops the matrix argument separately (3052 merges the stack adjustments)
void Model_520bd0::FUN_520bd0(Vec3_520bd0 *pos, Vec3_520bd0 *dir)
{
    void *m;
    FUN_5209a0(pos, dir);
    if (!alt)
        m = FUN_44bea0();
    else
        m = FUN_44bec0();
    FUN_409f90((D3DXMATRIX *)m);
    FUN_40a7d0(pos, pos);
    if (dir)
        FUN_40a820_b(dir, dir);
    FUN_40a010();
}
KEEP_METHOD(void, Model_520bd0, FUN_520bd0, (Vec3_520bd0 *, Vec3_520bd0 *))

struct Style_956ba0
{
    int f0;
    char pad4[0x18];
    short w1c;
    short w1e;
    int pad20;
    float f24;
    float f28;
    unsigned int color;
    int f30;
};
extern Style_956ba0 g_956ba0_style;


extern char g_7d68be;

struct Obj_437e90
{
    int pad0;
    Inner_48f8e0 task;
    int pad10;
    char b14;
    char pad15[3];
    int f18;

    void FUN_437e90();
};

void Obj_437e90::FUN_437e90()
{
    if (task.value == 1 && !b14)
    {
        g_98a6fc->h->FUN_526c20();
        g_98a6fc->h = 0;
        f18 = 0;
        b14 = 1;
        g_7d68be = 1;
        task.FUN_48f8e0();
    }
}
KEEP_METHOD(void, Obj_437e90, FUN_437e90, ())

struct FVec3_43f370
{
    float x, y, z;
};
int FUN_43eb60_r(int, FVec3_43f370 *, int *, int, int);

short FUN_43f370(const FVec3_43f370 *v)
{
    FVec3_43f370 p = *v;
    int idx;
    int t = FUN_43eb60_r(0x100, &p, &idx, 0, 0);
    short r = idx == -1 ? 0 : g_780228[t][idx];
    return r;
}
KEEP_FUNCTION(FUN_43f370)


extern unsigned char g_7df118[];

struct Global_45a2b0
{
    char FUN_456870();
    unsigned char FUN_459d10(int);
    unsigned char FUN_459e10(int);
};
extern Global_45a2b0 g_7de418_q;

unsigned char FUN_45a2b0(int i)
{
    if (g_78026c != 16)
        return g_7df118[i];
    if (g_780258 != 3 && g_780258 != 4)
        return 0;
    if (g_7de418_q.FUN_456870())
        return g_7de418_q.FUN_459d10(i);
    return g_7de418_q.FUN_459e10(i);
}
KEEP_FUNCTION(FUN_45a2b0)

void FUN_49efe0()
{
    if (FUN_4532e0() == 1)
    {
        FUN_42deb0(0x20, 9);
        FUN_429920(0x20, 9);
    }
    else
    {
        FUN_42deb0(0x21, 9);
        FUN_429920(0x21, 9);
    }
    FUN_42deb0(0x22, 9);
    FUN_429920(0x22, 9);
    FUN_42deb0(0x32, 9);
    FUN_429920(0x32, 9);
}
KEEP_FUNCTION(FUN_49efe0)

struct Clock_842110
{
    float time;
    float step;
    float next;
    int ticks;
};
extern Clock_842110 g_842110_clock;

// NONMATCHING: 3052 forwards the new step into both paths; the EXE reloads it after the if
void FUN_4af4a0()
{
    float old;
    if (g_842110_clock.next >= 0.0f)
    {
        g_842110_clock.step = g_842110_clock.next;
        g_842110_clock.next = -1.0f;
    }
    old = g_842110_clock.time;
    g_842110_clock.time = old + g_842110_clock.step;
    g_842110_clock.ticks = (int)g_842110_clock.time - (int)old;
}
KEEP_FUNCTION(FUN_4af4a0)

struct Sound_5c7170
{
    int id;
    int a;
    int b;
};
extern Sound_5c7170 g_5c7170[];
extern int g_689f58[];
extern int g_84a214;
extern int g_844968;
extern int g_84a2c4;
extern short g_84a2c0;
extern int g_8449dc;

void FUN_4c0b70()
{
    Sound_5c7170 *e = &g_5c7170[g_689f58[g_84a214 ? 12 : 0]];
    g_844968 = FUN_428460(e->id, 2, 1, e->a, e->b);
    g_84a2c4 = 0;
    g_84a2c0 = 0;
    g_8449dc = 0;
}
KEEP_FUNCTION(FUN_4c0b70)

extern char g_84b3a0[];

struct Text_4e66c0
{
    virtual void v0();
    virtual void v1();

    void FUN_468780(int, int);
    void FUN_468710(const char *);
    void FUN_4687c0(int, float);
    void FUN_468d70(int);
};

struct Menu_4e66c0
{
    char pad0[0x1fe3];
    char ready;
    Text_4e66c0 text;

    void FUN_4e66c0();
};

void Menu_4e66c0::FUN_4e66c0()
{
    ready = 0;
    text.v1();
    ready = 1;
    text.FUN_468780(0, 0x10);
    text.FUN_468710(g_84b3a0);
    text.FUN_4687c0(0, 50.0f);
    text.FUN_468d70(1);
}
KEEP_METHOD(void, Menu_4e66c0, FUN_4e66c0, ())

struct Track_507240
{
    char pad0[0xc];
    Vec3_520bd0 v;
    char pad18[8];
};

struct Owner_507240
{
    int id;
    char pad4[0x6c];
    Track_507240 *tracks;
};

struct Info_507240
{
    char pad0[0x58];
    Owner_507240 *owner;
};

struct Car_507240
{
    char pad0[0x80];
    Info_507240 *info;
    char pad84[0x75dc];
    int ready;
};

struct Obj_507240
{
    int pad0;
    Car_507240 *car;
    int id;
    int padc;
    int track;

    void FUN_507240(Vec3_520bd0 *out);
};

// NONMATCHING: EXE adds the 0xc field offset separately before the copy
void Obj_507240::FUN_507240(Vec3_520bd0 *out)
{
    if (car && car->info && car->ready && car->info->owner && car->info->owner->id == id && track >= 0)
    {
        Vec3_520bd0 *v = &car->info->owner->tracks[track].v;
        out->x = v->x;
        out->y = v->y;
        out->z = v->z;
    }
}
KEEP_METHOD(void, Obj_507240, FUN_507240, (Vec3_520bd0 *))

inline Entry_899b98 *entry_899b98(int a, int kind, int b)
{
    if (!kind)
        return &g_899b98[a + b];
    if (kind == 1)
        return &g_89a138[a][b];
    return &g_899d78[a][b];
}

void FUN_407c30(int a, int kind, int b, int v)
{
    *(int *)entry_899b98(a, kind, b) = v;
}
KEEP_FUNCTION(FUN_407c30)

void Game_444780::FUN_4430b0b()
{
    if (queued)
    {
        if (next)
        {
            FUN_441200(next);
            next = 0;
        }
        queued = 0;
    }
    if (started)
    {
        if (mode)
        {
            FUN_441200(mode);
            mode = 0;
        }
        started = 0;
    }
}
KEEP_METHOD(void, Game_444780, FUN_4430b0b, ())

struct Range_446340
{
    int id;
    char pad4[0xa0];
    int lo;
    int hi;
    int pos;
    int span;
    float a;
    float b;
    int c;

    void FUN_446340(int id, int lo, int hi, float a, float b, int c);
};

void Range_446340::FUN_446340(int id_, int lo_, int hi_, float a_, float b_, int c_)
{
    id = id_;
    hi = hi_;
    lo = lo_;
    a = a_;
    pos = 0;
    span = hi_ - lo_;
    b = b_;
    c = c_;
}
KEEP_METHOD(void, Range_446340, FUN_446340, (int, int, int, float, float, int))

extern int g_7d30c4;
extern int g_7d2dfc;
extern Obj_6a54e0 *g_7d30bc_mode;
extern Obj_6a54e0 *g_7d2df4;

void FUN_44d6c0(int key, int id)
{
    Obj_44c8d0 *o = FUN_44c8d0(key);
    if (o)
    {
        o->mode_id = id;
        o->mode = g_6a54e0[id];
    }
    if (!key)
    {
        g_7d30c4 = id;
        Obj_6a54e0 *m = g_6a54e0[o->mode_id];
        g_7d2dfc = id;
        g_7d30bc_mode = m;
        g_7d2df4 = g_6a54e0[o->mode_id];
    }
}
KEEP_FUNCTION(FUN_44d6c0)

struct Item_4544f0
{
    int words[0x22];
};

struct List_4544f0
{
    Item_4544f0 items[10];
    int count;

    void FUN_4544f0(int i);
};

// NONMATCHING: EXE loads the index before saving registers
void List_4544f0::FUN_4544f0(int i)
{
    count--;
    for (; i < count; i++)
        items[i] = items[i + 1];
}
KEEP_METHOD(void, List_4544f0, FUN_4544f0, (int))

extern void *g_81373c;

void FUN_47eca0()
{
    char *b;
    if (!g_81373c)
        g_81373c = malloc(0xed6c);
    b = g_813740;
    if (!b)
    {
        b = (char *)malloc(0x1dad8);
        g_813740 = b;
    }
    memset(g_81373c, 0, 0xed6c);
    memset(b, 0, 0x1dad8);
}
KEEP_FUNCTION(FUN_47eca0)

void FUN_448ad0(int i, int v);

struct Limit_48bf20
{
    int a;
    int b;
    int c;
};

struct Obj_48bf20
{
    char ready;
    char pad1[3];
    int f4;
    int f8;
    int fc;
    Limit_48bf20 limits[3];

    void FUN_48bf20();
};

// NONMATCHING: store scheduling around the argument pushes
void Obj_48bf20::FUN_48bf20()
{
    limits[0].a = 11;
    limits[0].c = 0;
    limits[0].b = 30;
    limits[1].a = 11;
    limits[1].c = 0;
    limits[1].b = 30;
    limits[2].a = 11;
    limits[2].c = 0;
    limits[2].b = 30;
    FUN_448ad0(0xba, 2);
    FUN_448ad0(0xbb, 2);
    f4 = 30;
    f8 = 30;
    fc = 30;
    ready = 1;
}
KEEP_METHOD(void, Obj_48bf20, FUN_48bf20, ())

void Menu_4c63f0::FUN_4ee6c0()
{
    s38.FUN_465250();
    s4c8.FUN_465250();
    f56c = 0;
    b570 = 0;
    s574.FUN_48e440();
    s9ec.FUN_465250();
    s4c8.FUN_465250();
    ba8c = 0;
    fa90 = 0;
}
KEEP_METHOD(void, Menu_4c63f0, FUN_4ee6c0, ())

struct Slots_403350
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual int v14();

    char pad4[0x50];
    int slots[7];

    int find(int v)
    {
        int i;
        for (i = 0; i < 7; i++)
        {
            if (slots[i] == v)
                return i;
        }
        return -1;
    }
    void FUN_403350(int slot);
    int FUN_4024a0(int i);
    char FUN_402610(int slot, int v);
};

void Slots_403350::FUN_403350(int slot)
{
    int v = v14();
    int i;
    if (v < 0 || v == 8 || v == -1)
        return;
    i = find(v);
    if (i >= 0 && i < 7)
        slots[i] = slots[slot];
    if (slot >= 0 && slot < 7)
        slots[slot] = v;
}
KEEP_METHOD(void, Slots_403350, FUN_403350, (int))

extern char g_988db4[];
extern char g_988e78[];
extern char g_988e8c[];
extern char g_830bec_c[];

struct Scene_430630
{
    char pad0[4];
    char b4;
    char pad5[7];
    int fc;

    void FUN_453c10(void *);
    void FUN_453c40();
    void FUN_430630();
};
extern Scene_430630 *g_7d68ac_scene4;

void Scene_430630::FUN_430630()
{
    if (!fc)
    {
        FUN_453c10(g_988db4);
        FUN_453c10(g_988e78);
        FUN_453c10(g_988e8c);
        FUN_453c10(&g_988eb4);
        FUN_453c10(g_830bec_c);
    }
    g_7d68ac_scene4 = this;
    b4 = 0;
    FUN_453c40();
}
KEEP_METHOD(void, Scene_430630, FUN_430630, ())

void Stack_446fc0::FUN_447090()
{
    int n;
    FUN_446d90(-1, -1, -1, -1, -1, -1, -1, -1);
    char *b = b1;
    Voice_446fc0 *v = voices;
    for (n = 4; n; n--)
    {
        v->sound.FUN_465250();
        v++;
        *b++ = 0;
    }
    count = 0;
    b0 = 0;
}
KEEP_METHOD(void, Stack_446fc0, FUN_447090, ())

struct Item_44fc60
{
    int used;
    int type;
    char pad8[0xc];
    int res;
    char pad18[0xc];
    int a;
    int b;
};
void FUN_44fbe0(Item_44fc60 *);

void FUN_44fc60(Item_44fc60 *it, int *a, int *b, int *res)
{
    if (it && it->used && it->type == 4)
    {
        if (a)
            *a = it->a;
        if (b)
            *b = it->b;
        if (res)
        {
            FUN_440cc0(res, &it->res);
            it->res = 0;
        }
    }
    FUN_44fbe0(it);
}
KEEP_FUNCTION(FUN_44fc60)

extern signed char g_65a7a7;

struct Car_453f80
{
    char pad0[8];
    int state;
    char padc[0xc];
    int score;
};

struct Team_453f80
{
    char pad0[0x14];
    int count;
    Car_453f80 *cars[8];

    void FUN_453f80(int *sum, int *out);
};

void Team_453f80::FUN_453f80(int *sum, int *out)
{
    int i;
    *sum = 0;
    for (i = 0; i < count; i++)
    {
        Car_453f80 *c = cars[i];
        if (c->state && c->state != 7)
            *sum += c->score;
    }
    *out = g_65a7a7 - *sum + 2;
}
KEEP_METHOD(void, Team_453f80, FUN_453f80, (int *, int *))

void FUN_47ee70(int *);

// NONMATCHING: EXE keeps the zero result in esi (3052 propagates the constant)
int FUN_47ef30(int mode)
{
    int flags[15];
    int r = 0;
    int i;
    FUN_47ee70(flags);
    if (!(mode == 2))
    {
        for (i = 0; i <= 4; i++)
        {
            if (!flags[i])
                return 1;
        }
    }
    else
    {
        for (i = 0; i <= 14; i++)
        {
            if (!flags[i])
                return 1;
        }
    }
    return r;
}
KEEP_FUNCTION(FUN_47ef30)

struct Pair_836370
{
    int key;
    int pad;
};
extern Pair_836370 *g_836370_p;

int FUN_495930(int i)
{
    Entry_495990 *e;
    unsigned int n;
    unsigned int count;
    unsigned int k;
    int key;
    if (g_836358 != 3)
        return 0;
    key = g_836370_p[i].key;
    e = (Entry_495990 *)FUN_4f1a90(g_5c1d6c, &g_836350);
    n = FUN_4f1ba0(g_5c1d6c, &g_836350);
    count = 0;
    for (k = 0; k < n; k++)
    {
        if (e[k].owner == key)
            count++;
    }
    return count;
}
KEEP_FUNCTION(FUN_495930)

void FUN_44c0a0(char value);
void FUN_44c0d0();
void FUN_448ad0(int i, int v);

void FUN_4bf2e0(int x)
{
    FUN_40ec60(0);
    FUN_44c0a0(10);
    FUN_49fa60();
    FUN_49a650();
    FUN_44c0d0();
    FUN_49a650();
    FUN_448ad0(FUN_46bbe0(x), 0);
    FUN_448ad0(0xba, 0);
    FUN_448ad0(0xbb, 0);
}
KEEP_FUNCTION(FUN_4bf2e0)

struct Scene_4c7f30
{
    char pad0[0x14];
    int count;
};
extern Scene_4c7f30 *g_7d68ac_scene5;

void Obj_4c7360::FUN_4c7f30()
{
    int i;
    if (g_7d68ac_scene5)
    {
        FUN_4c7360();
        for (i = 0; i < g_7d68ac_scene5->count && i < 6; i++)
        {
            if (i == sel1a84 && !b570)
                FUN_4c7b20(i, 1);
            else
                FUN_4c7b20(i, 0);
        }
    }
}
KEEP_METHOD(void, Obj_4c7360, FUN_4c7f30, ())

void Obj_4c7360::FUN_4c8c80()
{
    int i;
    if (g_7d68ac_scene5)
    {
        FUN_4c7360();
        for (i = 0; i < g_7d68ac_scene5->count && i < 6; i++)
        {
            if (i == sel56c && !b570)
                FUN_4c8880(i, 1);
            else
                FUN_4c8880(i, 0);
        }
    }
}
KEEP_METHOD(void, Obj_4c7360, FUN_4c8c80, ())

struct Grid_4e81d0
{
    char pad0[0x1dd];
    unsigned char marks[8][5];
};
unsigned char FUN_495930_c(int);

int FUN_4e81d0(int a, Grid_4e81d0 *g)
{
    int sum = 0;
    unsigned char n = FUN_495930_c(a);
    unsigned int i;
    for (i = 0; i < n; i++)
    {
        int v = g->marks[a][i];
        if (v == 7)
            return 7;
        sum += v;
    }
    if (n)
        return sum / n;
    return 7;
}
KEEP_FUNCTION(FUN_4e81d0)

struct Icon_5ce3a0
{
    int a;
    int b;
    int c;
};
extern Icon_5ce3a0 g_5ce3a0[];
extern int g_84b7f0;

struct Menu_4e8580
{
    char pad0[0x5d4];
    Sprite_465860 s;

    void FUN_4e8580();
    char FUN_4e8760();
};

void Menu_4e8580::FUN_4e8580()
{
    s.FUN_465250();
    s.FUN_465860(g_5ce3a0[g_84b7f0].a, g_5ce3a0[g_84b7f0].b, g_5ce3a0[g_84b7f0].c, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4e8580, FUN_4e8580, ())

extern Obj_454200 *g_7d68ac_b;
struct Iface_434e00
{
    virtual void v0();
    virtual void v1(int);
};
extern Iface_434e00 *g_7d68ac_i;
struct Global_434e00
{
    int FUN_56ee70();
};
extern Global_434e00 g_659930_g;
extern int g_659934;
extern char g_98a650[];
void FUN_454180(int, int);

// NONMATCHING: eax/ecx swapped for the scene pointer and the flag
void FUN_434e00()
{
    if ((g_7d68ac_b && g_7d68ac_b->b5) || (g_659930_g.FUN_56ee70() & 1))
        g_7d68ac_i->v1(0);
    else
    {
        if (!g_7d68ac_i)
            g_7d68ac_i = (Iface_434e00 *)g_98a650;
        g_659934 = -1;
        FUN_454180(1, 0);
    }
}
KEEP_FUNCTION(FUN_434e00)

extern char g_7d2938[0x420];
extern char g_7d2b18[0xf0];
void *FUN_4239c0(const char *, const char *);
void FUN_423bd0(void *);

void FUN_44a630()
{
    void *f;
    memset(g_7d2938, 0, sizeof(g_7d2938));
    f = FUN_4239c0("\\common\\lens_flare_offset.bin", "rb");
    if (f)
    {
        FUN_423cb0((int)g_7d2938, 0x420, 1, (int)f);
        FUN_423bd0(f);
    }
    memcpy(g_7d2b18, g_7d2938, 0xf0);
}
KEEP_FUNCTION(FUN_44a630)

struct View_493bb0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_48ef30(int);
};

struct Menu_493bb0
{
    char pad0[0x34];
    Inner_48dda0 s34;
    char pad35[0x517];
    View_493bb0 s54c;
    char pad550[0xacc];
    Iface_4c63f0 s101c;
    char pad1020[0x12ac];
    char b22cc;
    char b22cd;

    void FUN_4933a0();
    void FUN_493bb0();
};

void Menu_493bb0::FUN_493bb0()
{
    if (!b22cd)
    {
        s34.FUN_48dda0();
        if (b22cc)
            s54c.FUN_48ef30(-1456601);
        else
            s54c.FUN_48ef30(-1);
        s54c.v3();
        FUN_4933a0();
        s101c.v3();
    }
}
KEEP_METHOD(void, Menu_493bb0, FUN_493bb0, ())

struct Car_4a25f0
{
    int pad0;
    unsigned int flags;
};

// NONMATCHING: EXE keeps &c->flags in esi (3052 folds the offset)
void FUN_4a25f0(Car_4a25f0 *c)
{
    unsigned int r = FUN_4afb60();
    unsigned int *f = &c->flags;
    if (r)
        *f |= 0x100;
    else
        *f &= ~0x100;
    if (FUN_4afb90())
        *f |= 0x200;
    else
        *f &= ~0x200;
    if ((int)FUN_44bdb0() & 8)
        *f |= 0x400;
    else
        *f &= ~0x400;
}
KEEP_FUNCTION(FUN_4a25f0)

void FUN_519bd0(Vec3_520bd0 *out, const Vec3_520bd0 *a, const Vec3_520bd0 *b, float t)
{
    out->x = (b->x - a->x) * t + a->x;
    out->y = (b->y - a->y) * t + a->y;
    out->z = (b->z - a->z) * t + a->z;
}
KEEP_FUNCTION(FUN_519bd0)

void FUN_407c90(int a, int kind, int b, int v)
{
    ((int *)entry_899b98(a, kind, b))[1] = v;
}
KEEP_FUNCTION(FUN_407c90)

void FUN_4080a0(int a, int kind, int b, int v)
{
    ((int *)entry_899b98(a, kind, b))[0x14] = v;
}
KEEP_FUNCTION(FUN_4080a0)

void FUN_407d60(int a, int kind, int b, int v)
{
    ((int *)entry_899b98(a, kind, b))[0x24] = v;
}
KEEP_FUNCTION(FUN_407d60)

void FUN_408030(int a, int kind, int b, int v)
{
    ((int *)entry_899b98(a, kind, b))[0x23] = v;
}
KEEP_FUNCTION(FUN_408030)

struct Vec3_407fc0
{
    int x, y, z;
};

void FUN_407fc0(int a, int kind, int b, const Vec3_407fc0 *v)
{
    int *e = (int *)entry_899b98(a, kind, b);
    e[0x11] = v->x;
    e[0x12] = v->y;
    e[0x13] = v->z;
}
KEEP_FUNCTION(FUN_407fc0)

inline Entry_899b98 *entry_899b98_r(int a, int kind, int b)
{
    if (!kind)
        return &g_899b98[b + a];
    if (kind == 1)
        return &g_89a138[a][b];
    return &g_899d78[a][b];
}

void FUN_407cf0(int a, int kind, int b, int x, int y, int z)
{
    int *e = (int *)entry_899b98(a, kind, b);
    e[2] = x;
    e[3] = y;
    e[4] = z;
    e[5] = 0x3f800000;
}
KEEP_FUNCTION(FUN_407cf0)

void FUN_407dd0(int a, int kind, int b, int x, int y, int z)
{
    int *e = (int *)entry_899b98_r(a, kind, b);
    e[6] = x;
    e[7] = y;
    e[8] = z;
    e[9] = 0;
}
KEEP_FUNCTION(FUN_407dd0)

void FUN_407e40(int a, int kind, int b, int x, int y, int z)
{
    int *e = (int *)entry_899b98_r(a, kind, b);
    e[10] = x;
    e[11] = y;
    e[12] = z;
    e[13] = 0;
}
KEEP_FUNCTION(FUN_407e40)

// NONMATCHING: argument reload order for the angle call
void FUN_407f40(int a, int kind, int b, float yaw, float pitch)
{
    int *e = (int *)entry_899b98(a, kind, b);
    Vec3_44a430 v;
    e[0x21] = *(int *)&yaw;
    e[0x22] = *(int *)&pitch;
    FUN_44a430(yaw, pitch, &v);
    FUN_407fc0(a, kind, b, (const Vec3_407fc0 *)&v);
}
KEEP_FUNCTION(FUN_407f40)

void FUN_407eb0(int a, int kind, int b, int x, int y, int z)
{
    int *e = (int *)entry_899b98(a, kind, b);
    e[0xe] = x;
    e[0xf] = y;
    e[0x10] = z;
}
KEEP_FUNCTION(FUN_407eb0)

extern "C" __declspec(dllimport) DWORD __stdcall GetCurrentDirectoryA(DWORD, char *);
extern char g_98abe0[0x400];

const char *FUN_406b70()
{
    if (GetCurrentDirectoryA(0x3ff, g_98abe0))
    {
        strcat(g_98abe0, "\\SaveGame\\");
        return g_98abe0;
    }
    return ".\\SaveGame\\";
}
KEEP_FUNCTION(FUN_406b70)

struct DIPropRange_402f80
{
    DWORD size;
    DWORD header;
    DWORD obj;
    DWORD how;
    long min;
    long max;
};

struct DIDevice_402f80
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCapabilities(void *);
    virtual long __stdcall EnumObjects(void *, void *, DWORD);
    virtual long __stdcall GetProperty(const void *, void *);
    virtual long __stdcall SetProperty(const void *, const void *);
};

struct DIObject_402f80
{
    char pad0[0x18];
    DWORD type;
};

struct Pad_402f80
{
    char pad0[0xc];
    DIDevice_402f80 *device;
};

int __stdcall FUN_402f80(const DIObject_402f80 *obj, void *context)
{
    DIPropRange_402f80 range;
    range.size = sizeof(range);
    range.header = 0x10;
    range.how = 2;
    range.obj = obj->type;
    range.min = -0x8000;
    range.max = 0x7fff;
    if (((Pad_402f80 *)context)->device->SetProperty((const void *)4, &range) < 0)
        return 0;
    return 1;
}
KEEP_FUNCTION(FUN_402f80)

struct Entry_456560
{
    void FUN_456560(void *src);
    char pad[0x6c];
};
extern unsigned int g_850b34_n;
extern char *g_850b1c_c;

struct Table_4566c0
{
    unsigned int count;
    Entry_456560 entries[8];
    char pad364[8];
    char b36c;
    char pad36d[3];
    int f370;
    int f374;

    void FUN_4566c0();
};

void Table_4566c0::FUN_4566c0()
{
    unsigned int i;
    count = g_850b34_n;
    for (i = 0; i < count; i++)
        entries[i].FUN_456560(g_850b1c_c + i * 0x20);
    b36c = 0;
    f370 = 0;
    f374 = 0;
}
KEEP_METHOD(void, Table_4566c0, FUN_4566c0, ())

void Label_4edd50::FUN_4edcf0(const char *s)
{
    FUN_42c360(0x100);
    width = FUN_42c370(s);
    length = strlen(s);
    f20 = 0;
    fc = 0;
    strncpy(text, s, 100);
    end = 0;
}
KEEP_METHOD(void, Label_4edd50, FUN_4edcf0, (const char *))

extern Icon_5ce3a0 g_5cae00[];

struct Menu_4d3e80
{
    char pad0[0x938];
    Sprite_465860 s;

    void FUN_4d3e80(int i);
};

void Menu_4d3e80::FUN_4d3e80(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5cae00[i].a, g_5cae00[i].b, g_5cae00[i].c, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4d3e80, FUN_4d3e80, (int))

void FUN_43f950(int);

char FUN_4eea70(int k)
{
    switch (k)
    {
    case 0:
        FUN_43f950(1);
        return 1;
    case 1:
        FUN_43f950(0);
        return 1;
    case 2:
        FUN_43f950(3);
        return 1;
    case 3:
        FUN_43f950(2);
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4eea70)

extern int g_84ce70[];
extern int g_84d8e4[];
struct Range_5da050
{
    int start;
    int count;
};
extern const Range_5da050 g_5da050_r[];

void FUN_4f11b0(int i)
{
    int *slot = &g_84d6cc_slots[i];
    if (*slot)
        FUN_440cd0(slot);
    *slot = 0;
    g_84ce70[i] = 0;
    g_84d8e4[i] = 0;
    FUN_440330(g_5da050_r[i].start, g_5da050_r[i].count);
}
KEEP_FUNCTION(FUN_4f11b0)

float FUN_4af520(float next)
{
    float step = g_842110_clock.step;
    g_842110_clock.next = next;
    return step;
}
KEEP_FUNCTION(FUN_4af520)

struct Car_45df60
{
    char pad0[0xd36];
    signed char laps;
};

int FUN_45df60(Car_45df60 *c)
{
    int r = 0;
    if (c->laps > 0)
        r = 1;
    return r;
}
KEEP_FUNCTION(FUN_45df60)

void FUN_46c420()
{
    g_7f9460.FUN_5000e0(0);
    g_7f9460.FUN_4fe290();
}
KEEP_FUNCTION(FUN_46c420)

void FUN_49b2b0(short v)
{
    if (!FUN_43f9c0())
        g_8367bc -= v;
}
KEEP_FUNCTION(FUN_49b2b0)

void FUN_49a650_i(int);
void FUN_46bb20(int);

void FUN_49f4e0(int v)
{
    FUN_49a650_i(v);
    FUN_46bb20(v);
}
KEEP_FUNCTION(FUN_49f4e0)

struct Obj_51be10
{
    char pad0[0xb8];
    int mode;

    void FUN_51be10(int v);
};

void Obj_51be10::FUN_51be10(int v)
{
    if (v >= 0 && v <= 0x15)
        mode = v;
}
KEEP_METHOD(void, Obj_51be10, FUN_51be10, (int))

struct Cursor_446100
{
    char *base;
    int pad4;
    char *cur;
    int max;

    void FUN_446100(int i);
};

void Cursor_446100::FUN_446100(int i)
{
    if (i >= 0 && i <= max)
        cur = base + i;
}
KEEP_METHOD(void, Cursor_446100, FUN_446100, (int))

extern int g_635f40[];

int FUN_44be80(int i)
{
    if (i < 0x42)
        return g_635f40[i];
    return g_635f40[0];
}
KEEP_FUNCTION(FUN_44be80)

struct Course_455ab0
{
    char pad0[0x10];
    short laps;
};
extern Course_455ab0 *g_7f1930_c;

short FUN_455ab0()
{
    if (!g_7df34c)
        return 0;
    return g_7f1930_c->laps;
}
KEEP_FUNCTION(FUN_455ab0)

extern unsigned char g_7df110_u[];

int FUN_455b60(int i)
{
    FUN_42e030(g_7df110_u[i]);
    return 0;
}
KEEP_FUNCTION(FUN_455b60)

struct Entry_456da0
{
    char pad0[0x34];
    int active;
    char pad38[0x34];
};
extern Entry_456da0 g_7de420_e[];

int FUN_456da0(int i)
{
    return g_7de420_e[i].active != 0;
}
KEEP_FUNCTION(FUN_456da0)

struct Global_46c530
{
    int FUN_55a930();
};
extern Global_46c530 g_7f9460_c;
extern int g_7f95c4;
extern int g_800abc;

int FUN_46c530()
{
    return g_7f9460_c.FUN_55a930() ? g_7f95c4 : 0;
}
KEEP_FUNCTION(FUN_46c530)

int FUN_46c550()
{
    return g_7f9460_c.FUN_55a930() ? g_800abc : 0;
}
KEEP_FUNCTION(FUN_46c550)

struct Menu_48cbc0
{
    char pad0[0x960];
    Text_48ee80 t960;
    char pad[0xdec - 0x960 - sizeof(Text_48ee80)];
    Text_48ee80 tdec;

    void FUN_48cbc0(const char *s);
    void FUN_48cbe0(const char *s);
};

void Menu_48cbc0::FUN_48cbc0(const char *s)
{
    FUN_48ee80(&tdec, s);
}
KEEP_METHOD(void, Menu_48cbc0, FUN_48cbc0, (const char *))

void Menu_48cbc0::FUN_48cbe0(const char *s)
{
    FUN_48ee80(&t960, s);
}
KEEP_METHOD(void, Menu_48cbc0, FUN_48cbe0, (const char *))

extern int g_8361c0[];

int *FUN_496300(unsigned int i)
{
    if (i < (unsigned int)g_83639c)
        return &g_8361c0[i];
    return 0;
}
KEEP_FUNCTION(FUN_496300)

struct Entry_4b6f40
{
    char bytes[0x44];
};
extern int g_842860;
Entry_4b6f40 *FUN_45ae30_p();

Entry_4b6f40 *FUN_4b6f40()
{
    Entry_4b6f40 *e = FUN_45ae30_p();
    if (!e)
        return 0;
    return &e[g_842860];
}
KEEP_FUNCTION(FUN_4b6f40)

struct Menu_4c6640
{
    char pad0[0x1d80];
    Inner_48dda0 s1d80;

    void FUN_4c6640();
};
struct Scene_4c6640;
extern Scene_4c6640 *g_7d68ac_6;

void Menu_4c6640::FUN_4c6640()
{
    if (g_7d68ac_6)
        s1d80.FUN_48dc60(1);
}
KEEP_METHOD(void, Menu_4c6640, FUN_4c6640, ())

struct Menu_4deb40
{
    char pad0[0x34];
    Obj_465250 s34;
    char pad35[0x9f];
    Obj_465250 sd4;

    void FUN_4deb40();
};

void Menu_4deb40::FUN_4deb40()
{
    s34.FUN_465250();
    sd4.FUN_465250();
}
KEEP_METHOD(void, Menu_4deb40, FUN_4deb40, ())

struct Rec40_84bcf8
{
    char bytes[40];
};
extern Rec40_84bcf8 *g_84bcf8_r;

void FUN_4ef440(int n)
{
    g_84bcf8_r += n;
}
KEEP_FUNCTION(FUN_4ef440)

struct Block_403a30
{
    int words[0x40];
};

struct Obj_403a30
{
    char pad0[0x1d0];
    Block_403a30 cur;
    Block_403a30 prev;

    void FUN_403a30();
};

void Obj_403a30::FUN_403a30()
{
    prev = cur;
}
KEEP_METHOD(void, Obj_403a30, FUN_403a30, ())

extern int g_8999a0;
extern int g_899560[];

void FUN_4044c0()
{
    g_8999b8 = g_899560[--g_8999a0];
}
KEEP_FUNCTION(FUN_4044c0)

int FUN_42df70(int i)
{
    return ((int *)&g_956d88[i])[5] == 3;
}
KEEP_FUNCTION(FUN_42df70)

extern FILE g_735740;

void FUN_431bf0(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(&g_735740, format, args);
}
KEEP_FUNCTION(FUN_431bf0)


struct Flags_7d39f0
{
    unsigned int on : 1;
    unsigned int rest : 31;
};
extern Flags_7d39f0 g_7d39f0_f;

void FUN_44fe50(int on)
{
    g_7d39f0_f.on = on;
}
KEEP_FUNCTION(FUN_44fe50)

extern int g_7d3944;
extern int g_7d3874;


extern int g_7d3a68;
extern int g_7d3a6c[2];

int FUN_451950()
{
    int i = g_7d3a68 ^ 1;
    g_7d3a68 = i;
    return g_7d3a6c[i ^ 1];
}
KEEP_FUNCTION(FUN_451950)

extern short g_7d6720;

void FUN_452ed0(short a, short b)
{
    g_7d6728 = a;
    g_7d6720 = b;
}
KEEP_FUNCTION(FUN_452ed0)

void FUN_453050(int v)
{
    g_63960c->score += v;
}
KEEP_FUNCTION(FUN_453050)

void Obj_453c60::FUN_453c40()
{
    for (Node_453c60 *n = head; n; n = n->next)
        n->v1();
}
KEEP_METHOD(void, Obj_453c60, FUN_453c40, ())

extern char g_7d68d4;
struct Global_98aae0
{
    void FUN_437f50();
};
extern Global_98aae0 g_98aae0;

void FUN_454a70()
{
    g_7d68be = 0;
    g_7d68d4 = 1;
    g_98aae0.FUN_437f50();
}
KEEP_FUNCTION(FUN_454a70)

struct Global_7ee070
{
    void FUN_4562c0(int, int);
};
extern Global_7ee070 g_7ee070;
extern int g_63e0bc;
extern int g_63e0c0;

void FUN_456540()
{
    g_7ee070.FUN_4562c0(g_63e0bc, g_63e0c0);
}
KEEP_FUNCTION(FUN_456540)

int FUN_476300()
{
    if (g_80fb0c && (g_80fb0c->flags & 8))
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_476300)

int FUN_476320()
{
    if (g_80fb0c && (g_80fb0c->flags & 0x10))
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_476320)

extern char g_81044c;
extern int g_810438;

int FUN_47f120()
{
    return g_81044c == 1 ? g_810438 : 0;
}
KEEP_FUNCTION(FUN_47f120)

char __stdcall FUN_493db0(int v)
{
    if (v >= 0x21 && v < 0x75)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_493db0)

char FUN_4960a0(int);

int FUN_496580(int x)
{
    return FUN_4960a0(x) ? 20 : 10;
}
KEEP_FUNCTION(FUN_496580)

extern int g_836d10;

void FUN_49b170()
{
    g_836d10 = 0;
    FUN_428600();
    FUN_401030(0);
}
KEEP_FUNCTION(FUN_49b170)

extern unsigned char g_79fb4e;

int FUN_4b5fd0()
{
    if ((g_79fb4e & 3) != 2)
        return 0;
    return g_799ca0[7];
}
KEEP_FUNCTION(FUN_4b5fd0)

struct Menu_4e5ad0
{
    char pad0[0x34];
    Iface_4c63f0 s34;
    char pad38[0x12b4];
    List_48e490 s12ec;

    void FUN_4e5ad0();
};

void Menu_4e5ad0::FUN_4e5ad0()
{
    s12ec.FUN_48e440();
    s34.v4();
}
KEEP_METHOD(void, Menu_4e5ad0, FUN_4e5ad0, ())

struct Global_4ecf90
{
    void FUN_48f930();
};
extern Global_4ecf90 g_659930_x;

struct Menu_4ecf90
{
    void FUN_4ecd30();
    char FUN_4ecf90();
};

char Menu_4ecf90::FUN_4ecf90()
{
    g_659930_x.FUN_48f930();
    FUN_4ecd30();
    return 1;
}
KEEP_METHOD(char, Menu_4ecf90, FUN_4ecf90, ())

struct Obj_4f2260
{
    char pad0[0x54];
    int f54;
    char f58[4];

    void FUN_4f2260();
};

void Obj_4f2260::FUN_4f2260()
{
    FUN_5206e0(f58);
    f54 = 0;
}
KEEP_METHOD(void, Obj_4f2260, FUN_4f2260, ())

struct Obj_4fae90
{
    char pad0[0x7660];
    Car_45df60 *car;

    int FUN_4fae90();
};

int Obj_4fae90::FUN_4fae90()
{
    int r = 0;
    if (car->laps > 0)
        r = 1;
    return r;
}
KEEP_METHOD(int, Obj_4fae90, FUN_4fae90, ())

struct Obj_5084d0
{
    char pad0[0x1f50];
    int a;
    int b;

    void FUN_5084d0();
};

void Obj_5084d0::FUN_5084d0()
{
    FUN_49a650();
    a = 0;
    b = 0;
}
KEEP_METHOD(void, Obj_5084d0, FUN_5084d0, ())

void FUN_4044a0()
{
    g_899560[g_8999a0] = g_8999b8;
    g_8999a0++;
}
KEEP_FUNCTION(FUN_4044a0)

struct Part_446f30
{
    char FUN_446f30(int, int);
};

struct Game_440ed0
{
    char pad0[0x218];
    int mode;
    char pad21c[0x300];
    Part_446f30 part;

    char FUN_440ed0(int a, int b);
};

char Game_440ed0::FUN_440ed0(int a, int b)
{
    if (mode == 2)
        return part.FUN_446f30(a, b);
    return 0;
}
KEEP_METHOD(char, Game_440ed0, FUN_440ed0, (int, int))


struct Flags2_7d39f0
{
    unsigned int b0 : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int b3 : 1;
    unsigned int rest : 28;
};
extern Flags2_7d39f0 g_7d39f0_g;

void FUN_450110(int on)
{
    g_7d39f0_g.b1 = on;
}
KEEP_FUNCTION(FUN_450110)

struct Row_452cb0
{
    int a[4];
    int b[4];
    int c[4];
};

struct Ranks_452d00
{
    char pad0[0x40];
    Row_452cb0 rows[2];
    int ranks[8];
};
extern Ranks_452d00 *g_63960c_r;
extern int g_7d6724;

void FUN_452d00(unsigned short i)
{
    g_63960c_r->ranks[i] = g_7d6724;
}
KEEP_FUNCTION(FUN_452d00)

int FUN_455bf0(int i)
{
    return ((signed char *)FUN_42e030(g_7df110_u[i]))[0x74];
}
KEEP_FUNCTION(FUN_455bf0)

// NONMATCHING: compare operand order (the EXE reuses the first compare's carry)
int __cdecl FUN_487920(const void *pa, const void *pb)
{
    unsigned int a = *(const unsigned int *)pa;
    unsigned int b = *(const unsigned int *)pb;
    return a < b ? -1 : a > b;
}
KEEP_FUNCTION(FUN_487920)

struct Slot_48bfc0
{
    int used;
    int pad[2];
};

struct Obj_48bfc0
{
    char pad0[0x18];
    Slot_48bfc0 slots[3];

    char FUN_48bfc0();
};

char Obj_48bfc0::FUN_48bfc0()
{
    int i;
    for (i = 0; i < 3; i++)
    {
        if (slots[i].used)
            return 0;
    }
    return 1;
}
KEEP_METHOD(char, Obj_48bfc0, FUN_48bfc0, ())

struct Pos_48e260
{
    char pad0[0x20];
    float x20;
    float x24;
    float x28;
    char pad2c[8];
    float x34;
    float x38;
    char pad3c[0x420];
    float x45c;
    float x460;
    char pad464[0x14];
    float x478;
    float x47c;

    void FUN_48e260(float a, float b);
    void FUN_48e530(float a, float b);
    void FUN_4ed8a0(float a, float b);
    void placeholder_4ed8a0(float a, float b);
    void FUN_48e280(float a, float b);
    void FUN_48ef50(float a, float b);
};

void Pos_48e260::FUN_48e260(float a, float b)
{
    x24 = a;
    x28 = b;
}
KEEP_METHOD(void, Pos_48e260, FUN_48e260, (float, float))

void Pos_48e260::FUN_48e530(float a, float b)
{
    x34 = a;
    x38 = b;
}
KEEP_METHOD(void, Pos_48e260, FUN_48e530, (float, float))

void Pos_48e260::placeholder_4ed8a0(float a, float b)
{
    x20 = a;
    x24 = b;
}
KEEP_METHOD(void, Pos_48e260, placeholder_4ed8a0, (float, float))

void Pos_48e260::FUN_48e280(float a, float b)
{
    x45c = a;
    x460 = b;
}
KEEP_METHOD(void, Pos_48e260, FUN_48e280, (float, float))

void Pos_48e260::FUN_48ef50(float a, float b)
{
    x478 = a;
    x47c = b;
}
KEEP_METHOD(void, Pos_48e260, FUN_48ef50, (float, float))

char Reader_491860::FUN_491840(int offset, int count)
{
    char sum = 0;
    char *p;
    if (count > 0)
    {
        p = data + offset;
        do
        {
            sum += *p++;
        } while (--count);
    }
    return sum;
}
KEEP_METHOD(char, Reader_491860, FUN_491840, (int, int))

struct Slot_4940b0
{
    char pad0[0x14];
    int id;
    char pad18[0x28];
};

struct Obj_4940b0
{
    Slot_4940b0 slots[5];

    char FUN_4940b0();
};

char Obj_4940b0::FUN_4940b0()
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (slots[i].id != -1)
            return 0;
    }
    return 1;
}
KEEP_METHOD(char, Obj_4940b0, FUN_4940b0, ())

struct Obj_496390
{
    int pad0[2];
    int f8;
};
extern Obj_496390 *g_83637c_o;

int FUN_496390()
{
    if (g_780258 == 4 || !g_83637c_o)
        return 0;
    return g_83637c_o->f8;
}
KEEP_FUNCTION(FUN_496390)

int FUN_428440(int, int, int, int);

void FUN_4999d0()
{
    g_67f614 = FUN_428440(0x480000, 3, 0x28, 0x3b);
}
KEEP_FUNCTION(FUN_4999d0)

extern int g_687778;

void FUN_4b7360()
{
    FUN_4285a0(g_687778);
    g_687778 = -1;
}
KEEP_FUNCTION(FUN_4b7360)

extern int g_84b208;

struct Menu_4d6510
{
    char pad0[0x9bc];
    Iface_4c63f0 s9bc;

    void FUN_4d6510();
};

void Menu_4d6510::FUN_4d6510()
{
    if (!g_84b208)
        s9bc.v3();
}
KEEP_METHOD(void, Menu_4d6510, FUN_4d6510, ())

extern int g_84b7f8;
extern int g_84b7f4;

char Menu_4e8580::FUN_4e8760()
{
    FUN_4e8580();
    g_84b7f8 = 0;
    g_84b7f4 = 0;
    FUN_496380();
    return 1;
}
KEEP_METHOD(char, Menu_4e8580, FUN_4e8760, ())

extern char g_850b05;
extern int g_850b10;

char FUN_4f5320()
{
    g_850b04 = 0;
    g_850b05 = 0;
    g_850b2c = 0;
    g_850b10 = 0;
    return 1;
}
KEEP_FUNCTION(FUN_4f5320)

struct Obj_4f58f0
{
    short w0;
    short w2;
    int f4;
    int f8;
    char bc;
    char padd[3];
    int f10;

    void FUN_4f58f0();
};

void Obj_4f58f0::FUN_4f58f0()
{
    w0 = 0;
    w2 = 0;
    f4 = -1;
    f8 = -1;
    bc = 0;
    f10 = 0;
}
KEEP_METHOD(void, Obj_4f58f0, FUN_4f58f0, ())

struct Obj2_4fe8e0
{
    char pad0[0x5e6c];
    int a5e6c;
    char pad5e70[0x1c];
    int a5e8c;
    char pad5e90[0x7c];
    int a5f0c;
    char pad5f10[0x1c];
    int a5f2c;
    char pad5f30[0x7c];
    int a5fac;
    char pad5fb0[0x1c];
    int a5fcc;

    void FUN_4fe8e0(int v);
    void FUN_4fe900(int v);
};

void Obj2_4fe8e0::FUN_4fe8e0(int v)
{
    a5e8c = v;
    a5f2c = v;
    a5fcc = v;
}
KEEP_METHOD(void, Obj2_4fe8e0, FUN_4fe8e0, (int))

void Obj2_4fe8e0::FUN_4fe900(int v)
{
    a5e6c = v;
    a5f0c = v;
    a5fac = v;
}
KEEP_METHOD(void, Obj2_4fe8e0, FUN_4fe900, (int))

void FUN_514bf0(const int *index)
{
    g_8577d8[*index].FUN_514910(index);
}
KEEP_FUNCTION(FUN_514bf0)

void FUN_514c10(const int *index)
{
    g_8577d8[*index].FUN_514ac0(index);
}
KEEP_FUNCTION(FUN_514c10)

void FUN_514e60(const int *index)
{
    g_8577d8[*index].FUN_514c30(index);
}
KEEP_FUNCTION(FUN_514e60)

void Obj_445ee0::FUN_51bfb0()
{
    FUN_445ee0();
    if (value)
        FUN_445ef0();
}
KEEP_METHOD(void, Obj_445ee0, FUN_51bfb0, ())

void FUN_424790()
{
    g_9560f0 = g_624238;
    FUN_427630();
}
KEEP_FUNCTION(FUN_424790)

struct Obj_432c60
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[8];
    int f18;

    void FUN_432c60();
};

void Obj_432c60::FUN_432c60()
{
    f18 = -1;
    task.FUN_48f8e0();
    task.value = 1;
}
KEEP_METHOD(void, Obj_432c60, FUN_432c60, ())

struct Entry_988f80
{
    char pad0;
    char ready;
    char pad2[0x2e];
};
extern Entry_988f80 g_988f80[20];

char FUN_434dc0()
{
    int i;
    for (i = 0; i < 20; i++)
    {
        if (!g_988f80[i].ready)
            return 0;
    }
    return 1;
}
KEEP_FUNCTION(FUN_434dc0)

struct Part_4066d0
{
    char pad0[0x28];
    int value;
};

struct Mesh_4066d0
{
    char pad0[0x24];
    int count;
};

struct Rec_4066d0
{
    char pad0[0x18];
    Mesh_4066d0 *mesh;
    char pad1c[0x14];
    char *parts;
    char pad34[8];
};

struct Slot_4066d0
{
    char pad0[0xc];
    unsigned int count;
    char pad10[0x10];
    Rec_4066d0 **recs;
};

int FUN_4066d0(unsigned int id, int v)
{
    unsigned int lo;
    Slot_4066d0 *s;
    Rec_4066d0 *r;
    char *p;
    int n;
    if (id != 0xffffffff)
    {
        lo = id & 0xffff;
        s = (Slot_4066d0 *)FUN_448810(id >> 16);
        if (lo < s->count)
        {
            r = &(*s->recs)[lo];
            n = r->mesh->count;
            p = r->parts;
            for (; n > 0; n--)
            {
                *(int *)(p + 0x28) = v;
                p += 0x2c;
            }
            return 1;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_4066d0)

struct Game_434de0
{
    char pad0[0x16d4];
    int a;
    int b;

    char FUN_434de0();
};

char Game_434de0::FUN_434de0()
{
    if (!a && !b)
        return 1;
    return 0;
}
KEEP_METHOD(char, Game_434de0, FUN_434de0, ())


struct Entry_4591f0
{
    char pad0[5];
    char b5;
    char pad6[0x66];
};
extern Entry_4591f0 g_7de420_f[];

char FUN_4591f0(int i)
{
    if (g_7d68ac_v)
        return g_7de420_f[i].b5;
    return 0;
}
KEEP_FUNCTION(FUN_4591f0)

struct Obj_465750
{
    char pad0[0x40];
    Vec3_520bd0 pos;

    void FUN_465750(Vec3_520bd0 *out);
};

void Obj_465750::FUN_465750(Vec3_520bd0 *out)
{
    *out = pos;
}
KEEP_METHOD(void, Obj_465750, FUN_465750, (Vec3_520bd0 *))

void FUN_46c2d0(int v)
{
    FUN_43f940(5);
    g_7f9460.FUN_482b90(v);
}
KEEP_FUNCTION(FUN_46c2d0)

void FUN_42d1a0(int, int, int, float);

void FUN_4aef60()
{
    FUN_42d1a0(0x130001, -0xc0, -16, 4.0f);
}
KEEP_FUNCTION(FUN_4aef60)

void FUN_4af100()
{
    FUN_42d1a0(0x130000, -0xc0, -16, 4.0f);
}
KEEP_FUNCTION(FUN_4af100)

int FUN_450670();
void FUN_4ba3a0();

void FUN_4ba790()
{
    if (FUN_450670() == 300)
    {
        FUN_4ba3a0();
        FUN_424940(0x5d);
    }
}
KEEP_FUNCTION(FUN_4ba790)

extern int g_84477c;
extern int g_844730;
void FUN_4bc390();

void FUN_4bc9c0()
{
    g_84477c = 0;
    FUN_4bc390();
    g_844730 = 0;
}
KEEP_FUNCTION(FUN_4bc9c0)

extern int g_68a670;
void FUN_42d710(int, int);

void FUN_4c50a0()
{
    if (g_84a9fd)
        FUN_42d710(0, g_68a670);
}
KEEP_FUNCTION(FUN_4c50a0)

struct Menu_4c8d70
{
    char pad0[0x1e0];
    Iface_4c63f0 s1e0;
    char pad1e4[0x13ec];
    char b15d0;

    void FUN_4c8d70();
};

void Menu_4c8d70::FUN_4c8d70()
{
    if (b15d0)
        s1e0.v3();
}
KEEP_METHOD(void, Menu_4c8d70, FUN_4c8d70, ())

struct Obj_5096a0
{
    char pad0[0xc];
    int fc;
    float f10;
    int pad14;
    int f18;

    void FUN_5096a0();
};

void Obj_5096a0::FUN_5096a0()
{
    FUN_49a650();
    fc = 0;
    f10 = 0.0f;
    f18 = 0;
}
KEEP_METHOD(void, Obj_5096a0, FUN_5096a0, ())

struct Writer_5162d0
{
    virtual void write(const void *data, int size);
};
extern char g_7d68a4_c;

void FUN_5162d0(Writer_5162d0 *w)
{
    int v;
    *(char *)&v = g_7d68a4_c;
    w->write(&v, 1);
}
KEEP_FUNCTION(FUN_5162d0)

extern Node_453c60 g_988efc;

int *Obj_453c60::FUN_435ec0()
{
    if (b4)
        return g_988efc.pad[0] ? &g_988efc.pad[0] : 0;
    return FUN_453cd0();
}
KEEP_METHOD(int *, Obj_453c60, FUN_435ec0, ())

extern Deletable_40e3b0 *g_85dec8;
extern Deletable_40e3b0 *g_85deb0;
extern Deletable_40e3b0 *g_85ded0;

void FUN_438cd0()
{
    if (g_85dec8)
    {
        delete g_85dec8;
        g_85dec8 = 0;
    }
}
KEEP_FUNCTION(FUN_438cd0)

void FUN_438cf0()
{
    if (g_85deb0)
    {
        delete g_85deb0;
        g_85deb0 = 0;
    }
}
KEEP_FUNCTION(FUN_438cf0)

void FUN_4586f0()
{
    if (g_85ded0)
    {
        delete g_85ded0;
        g_85ded0 = 0;
    }
}
KEEP_FUNCTION(FUN_4586f0)

extern int g_7d30d4;
extern int g_7d30d8;

int FUN_44b800()
{
    if (!g_7d30d4 && !g_7d30d8)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_44b800)

struct Course_455bd0
{
    char pad0[0x6c];
    char flags[1];
};
extern Course_455bd0 *g_7f1930_d;

char FUN_455bd0(int i)
{
    if (!g_7df34c)
        return 0;
    return g_7f1930_d->flags[i];
}
KEEP_FUNCTION(FUN_455bd0)

extern int g_64e194;

BlockA0 *FUN_477350()
{
    if (g_64e194 < 0)
        return 0;
    return &g_80fb00[g_64e194];
}
KEEP_FUNCTION(FUN_477350)

struct Slot_494010
{
    char pad0[0x30];
    __int64 value;
    char pad38[8];
};

struct Obj_494010
{
    Slot_494010 slots[1];

    char FUN_494010(int i);
};

char Obj_494010::FUN_494010(int i)
{
    if (!slots[i].value)
        return 0;
    return 1;
}
KEEP_METHOD(char, Obj_494010, FUN_494010, (int))

void FUN_46bd30_i(int);
void FUN_49a650_ii(int, void *);
extern char g_82e7f0[];

void FUN_49f3e0(int v)
{
    FUN_46bd30_i(v);
    FUN_49a650_ii(v, g_82e7f0);
}
KEEP_FUNCTION(FUN_49f3e0)

void FUN_4aef30()
{
    FUN_40ec60(-1);
    *FUN_440a60(4, 0) = 0.0f;
}
KEEP_FUNCTION(FUN_4aef30)

struct Part_51b7b0
{
    void FUN_51b7b0(void *, int, int);
};
extern char g_5c9684[];

struct Menu_4c5bd0
{
    int pad0;
    int f4;
    char pad8[0x2c];
    Part_51b7b0 s34;

    char FUN_4c5bd0();
};

char Menu_4c5bd0::FUN_4c5bd0()
{
    f4 = 0x53;
    s34.FUN_51b7b0(g_5c9684, 0, 4);
    return 1;
}
KEEP_METHOD(char, Menu_4c5bd0, FUN_4c5bd0, ())

struct Part_51edc0
{
    void FUN_51edc0();
};

struct Menu_4db400
{
    char pad0[0x44];
    Part_51edc0 s44;
    char pad45[0x270ff];
    Iface_4c63f0 s27144;

    void FUN_4db400();
};

void Menu_4db400::FUN_4db400()
{
    s44.FUN_51edc0();
    s27144.v3();
}
KEEP_METHOD(void, Menu_4db400, FUN_4db400, ())

int __stdcall FUN_4eb1c0(int v)
{
    if (v == 0x44 || v == 0x45)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4eb1c0)

int FUN_4ef710()
{
    int r = 4;
    if (g_78024c >= 2 && g_78024c <= 3)
        r = 14;
    return r;
}
KEEP_FUNCTION(FUN_4ef710)

void FUN_4f5360()
{
    if (!g_850b10)
    {
        g_850b04 = 0;
        g_850b10 = 2;
    }
}
KEEP_FUNCTION(FUN_4f5360)

int Slots_403350::FUN_4024a0(int i)
{
    if (i >= 0 && i < 7)
        return slots[i];
    return 8;
}
KEEP_METHOD(int, Slots_403350, FUN_4024a0, (int))

void FUN_43fb40(int, int, int);

void FUN_440ca0(int bit)
{
    FUN_43fb40(1 << bit, 0, 0x199);
}
KEEP_FUNCTION(FUN_440ca0)

struct Obj_4413f0
{
    char pad0[0xcf4];
    Obj_465250 scf4;
    char padcf5[0x9f];
    char bd94;

    void FUN_4413f0(char v);
};

void Obj_4413f0::FUN_4413f0(char v)
{
    bd94 = v;
    if (!v)
        scf4.FUN_465250();
}
KEEP_METHOD(void, Obj_4413f0, FUN_4413f0, (char))

int Lobby_442e70::FUN_443040()
{
    if (count > 0)
        return players[count - 1]->FUN_564c90();
    return 0x53;
}
KEEP_METHOD(int, Lobby_442e70, FUN_443040, ())

extern int g_7d3950;
extern int g_7d3990;
void FUN_47dc00();

void FUN_44fe10()
{
    FUN_47dc00();
    FUN_49a650();
    g_7d39f0 = 0;
    g_7d3950 = 0;
    g_7d3990 = 0;
}
KEEP_FUNCTION(FUN_44fe10)

struct Text_468750
{
    char pad0[0x5f4];
    char text[0x40];

    void FUN_468750(char *dst, int n);
};

void Text_468750::FUN_468750(char *dst, int n)
{
    strncpy(dst, text, n);
}
KEEP_METHOD(void, Text_468750, FUN_468750, (char *, int))

struct Obj_4762e0
{
    char pad0[0x30];
    unsigned int flags;
};
extern Obj_4762e0 *g_80fb0c_f;

int FUN_4762e0()
{
    if (g_80fb0c_f && (g_80fb0c_f->flags & 3) == 3)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4762e0)

struct Race_4879b0
{
    int pad0;
    unsigned int flags;
};
extern Race_4879b0 *g_799d18_r;
void FUN_487880();

void FUN_4879b0()
{
    if ((g_799d18_r->flags & 0xc000) == 0x4000)
        FUN_487880();
}
KEEP_FUNCTION(FUN_4879b0)

struct Item_48bd20
{
    char bytes[0x24];
};

struct List_48bd20
{
    int count;
    Item_48bd20 *items;
};

Item_48bd20 *FUN_48bd20(List_48bd20 *l)
{
    if (l && l->count > 0)
        return &l->items[l->count - 1];
    return 0;
}
KEEP_FUNCTION(FUN_48bd20)

extern int g_83db04;

void FUN_49f2d0()
{
    g_83db04 = 2;
    FUN_42dfb0(0x13);
    FUN_4401d0(3);
}
KEEP_FUNCTION(FUN_49f2d0)

struct Cursor_4ed930
{
    int cur;
    int max;

    char FUN_4ed930(int v);
};

char Cursor_4ed930::FUN_4ed930(int v)
{
    if (cur < max && cur > -1)
    {
        cur = v;
        return 1;
    }
    return 0;
}
KEEP_METHOD(char, Cursor_4ed930, FUN_4ed930, (int))

void FUN_4f0380(int i)
{
    g_84d6cc_slots[i] = 0;
    g_84ce70[i] = 0;
    g_84d8e4[i] = 0;
}
KEEP_FUNCTION(FUN_4f0380)

struct Obj_50b760
{
    char pad0[0xc];
    int fc;
    int f10;
    int f14;
    int f18;

    void FUN_50b760();
};

void Obj_50b760::FUN_50b760()
{
    FUN_49a650();
    f10 = 0;
    f14 = -1;
    f18 = 0;
    fc = 0;
}
KEEP_METHOD(void, Obj_50b760, FUN_50b760, ())

struct Spec_5148d0
{
    int index;
    int pad4;
    int value;
};

void FUN_5148d0(const Spec_5148d0 *s)
{
    g_8577d8[s->index].FUN_513a30(s->value);
}
KEEP_FUNCTION(FUN_5148d0)

void FUN_5148f0(const Spec_5148d0 *s)
{
    g_8577d8[s->index].FUN_513ba0(s->value);
}
KEEP_FUNCTION(FUN_5148f0)

extern char g_77ff90_b[];

void FUN_515ec0(Writer_5162d0 *w)
{
    if ((char *)g_7d68ac_session == g_98a650)
        w->write(g_77ff90_b, 0x14);
}
KEEP_FUNCTION(FUN_515ec0)

short FUN_401810(int a, int b)
{
    if (b == -1)
        return 0;
    return g_780228[a][b];
}
KEEP_FUNCTION(FUN_401810)

extern int g_955ac4;

int FUN_423170(void *h)
{
    if (h && g_955ac4 == 0x103)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_423170)

int FUN_4299a0()
{
    int i;
    for (i = 0; i < 43; i++)
    {
        if (g_9565b0[i].b != 2)
            return 0;
    }
    return 1;
}
KEEP_FUNCTION(FUN_4299a0)

int FUN_42df90()
{
    int i;
    for (i = 0; i < 75; i++)
    {
        if (((int *)&g_956d88[i])[5] != 3)
            return 0;
    }
    return 1;
}
KEEP_FUNCTION(FUN_42df90)

extern char g_780248_c;

int FUN_43fa90()
{
    if (!g_780248_c)
        g_780250--;
    return g_780250 <= 0;
}
KEEP_FUNCTION(FUN_43fa90)

extern signed char g_632e8c[];
void FUN_4c8fc0(int, int);

void __stdcall FUN_447730(int i, int n)
{
    FUN_4c8fc0(g_632e8c[i], n - 1);
}
KEEP_FUNCTION(FUN_447730)

void FUN_44fef0(int on)
{
    g_7d39f0_g.b2 = on;
}
KEEP_FUNCTION(FUN_44fef0)

void FUN_450140(int on)
{
    g_7d39f0_g.b3 = on;
}
KEEP_FUNCTION(FUN_450140)

extern unsigned int g_7d38e8;

void FUN_4502e0(int k)
{
    if (k == 0)
        g_7d38e8 |= 0x10;
    else if (k == 1)
        g_7d38e8 |= 0x20;
}
KEEP_FUNCTION(FUN_4502e0)

extern int g_7ee230;
int FUN_417f70();

void FUN_455130()
{
    if (!g_7df34c || g_7df108)
        g_7ee230 = FUN_417f70();
}
KEEP_FUNCTION(FUN_455130)

struct Car_455a90
{
    char pad0[0xdb1];
    char bdb1;
    char paddb2[6];
    short wdb8;
    short wdba;
};

void FUN_455a90(Car_455a90 *c)
{
    c->bdb1 = 0;
    c->wdb8 = 0;
    c->wdba = 0x708;
}
KEEP_FUNCTION(FUN_455a90)

struct Car_476740
{
    char pad0[0xb64];
    short timer;
    char padb66[0xf6];
    unsigned int flags;

    void FUN_476740();
};

void Car_476740::FUN_476740()
{
    if (!(flags & 1))
    {
        timer = 60;
        flags |= 1;
    }
}
KEEP_METHOD(void, Car_476740, FUN_476740, ())

struct Obj_487d40
{
    int pad0;
    unsigned int flags;
};

void FUN_487d40(Obj_487d40 *o, int on)
{
    if (on)
        o->flags |= 8;
    else
        o->flags &= ~8;
}
KEEP_FUNCTION(FUN_487d40)

extern unsigned char g_830395_u;
void FUN_48b550(int *, int, unsigned char);

void FUN_48b950()
{
    FUN_48b550(&g_830384, g_656234, g_830395_u);
}
KEEP_FUNCTION(FUN_48b950)

void FUN_4958a0(int i, int b)
{
    g_67e6a4 = g_836370_p[i].key;
    g_67e6a8 = b;
}
KEEP_FUNCTION(FUN_4958a0)

extern int g_67f638;
void FUN_4ef510();

void FUN_49b7c0()
{
    FUN_4285a0(g_67f638);
    g_67f638 = -1;
    FUN_4ef510();
}
KEEP_FUNCTION(FUN_49b7c0)

extern char g_841bc8;
extern int g_841bd0[0xf0];

void FUN_49fa60()
{
    g_841bc9 = 0;
    g_841bc8 = 0;
    memset(g_841bd0, 0, sizeof(g_841bd0));
}

void FUN_4a8a70()
{
    memset(FUN_440a60(0x80, 1), 0, 0x80);
}
KEEP_FUNCTION(FUN_4a8a70)

void FUN_4a9c50()
{
    memset(FUN_440a60(0x120, 2), 0, 0x120);
}
KEEP_FUNCTION(FUN_4a9c50)

void FUN_4aada0()
{
    memset(FUN_440a60(0xd0, 1), 0, 0xd0);
}
KEEP_FUNCTION(FUN_4aada0)

void FUN_4af0e0()
{
    FUN_4285a0(g_68479c);
    g_68479c = -1;
    FUN_440b20();
}
KEEP_FUNCTION(FUN_4af0e0)

void FUN_4b88b0(int)
{
    FUN_4285a0(g_84288c);
    FUN_4285a0(g_8428b0);
}
KEEP_FUNCTION(FUN_4b88b0)

void FUN_4be020();
void FUN_4be150();

int FUN_4bea50()
{
    if (FUN_450670() >= 0x78)
    {
        FUN_4be020();
        FUN_4be150();
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4bea50)

int FUN_4bfb70()
{
    if (FUN_4035f0_b()->busy <= 0)
        return FUN_4536f0(8);
    return 0;
}
KEEP_FUNCTION(FUN_4bfb70)

struct Screen_4eb270
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    void FUN_48d600();
    int FUN_4eb270();
};

int Screen_4eb270::FUN_4eb270()
{
    FUN_48d600();
    return v5(1) ? 0 : 2;
}
KEEP_METHOD(int, Screen_4eb270, FUN_4eb270, ())

struct Bit_4037e0
{
    unsigned char lo : 7;
    unsigned char on : 1;
};

struct Bits_4037e0
{
    int pad0;
    char ready;
    char pad5[0x1cb];
    Bit_4037e0 bits[0x100];

    char FUN_4037e0(unsigned char i);
};

char Bits_4037e0::FUN_4037e0(unsigned char i)
{
    if (!ready)
        return 0;
    return bits[i].on;
}
KEEP_METHOD(char, Bits_4037e0, FUN_4037e0, (unsigned char))

const char *FUN_4303f0();

char FUN_4304b0(int *out)
{
    const char *s = FUN_4303f0();
    if (!s)
        return 0;
    *out = atoi(s);
    return 1;
}
KEEP_FUNCTION(FUN_4304b0)

struct Obj_432ab0
{
    char pad0[0x14];
    Obj_525f80 *res;

    void FUN_48f900();
    void FUN_432ab0();
};

void Obj_432ab0::FUN_432ab0()
{
    if (res)
    {
        res->FUN_525f80();
        res = 0;
    }
    FUN_48f900();
}
KEEP_METHOD(void, Obj_432ab0, FUN_432ab0, ())

int __cdecl FUN_448a50(const void *pa, const void *pb)
{
    int a = *(const int *)pa;
    int b = *(const int *)pb;
    if (a < b)
        return -1;
    return a > b;
}
KEEP_FUNCTION(FUN_448a50)

void FUN_44ba80(int n)
{
    if (n % 25 == 0)
        FUN_4249f0(0x83);
}
KEEP_FUNCTION(FUN_44ba80)

struct Part_46bbf0
{
    char pad0[0x98];
    char a[3][0x20];
    char pad[0x10];
    char b[4][0x10];
};
extern Part_46bbf0 *g_5b2f68[];

struct Car_46bbf0
{
    char pad0[0x11];
    signed char model;
};

char *FUN_46bbf0(Car_46bbf0 *c, int i)
{
    return g_5b2f68[c->model]->a[i];
}
KEEP_FUNCTION(FUN_46bbf0)

char *FUN_46bc10(Car_46bbf0 *c, int i)
{
    return g_5b2f68[c->model]->b[i];
}
KEEP_FUNCTION(FUN_46bc10)

struct Obj_48bf00
{
    int f0;
    int f4;
    char b8;
    char pad9[3];
    int fc;
    int f10;
    char pad14[0x7c];
    char b90;

    __declspec(dllexport) Obj_48bf00();
};

Obj_48bf00::Obj_48bf00()
{
    f0 = 0;
    f4 = 1;
    b8 = 1;
    fc = 0;
    f10 = 0;
    b90 = 0;
}

extern int g_8420f8;
int FUN_428880(int index);

void FUN_4aeec0()
{
    if (FUN_428880(g_8420f8) == 3)
        g_8420fc = 1;
}
KEEP_FUNCTION(FUN_4aeec0)

extern char g_842874_c;
extern char g_84286c;
extern char g_842828;


struct Screen_4e1680
{
    char pad0[0x9d54];
    Iface_4c63f0 s9d54;
    char pad9d58[0x12ac];
    List_4eda60 sb004;

    void FUN_4e1680();
};

void Screen_4e1680::FUN_4e1680()
{
    s9d54.v4();
    sb004.FUN_4eda60();
}
KEEP_METHOD(void, Screen_4e1680, FUN_4e1680, ())

char Slots_403350::FUN_402610(int slot, int v)
{
    if (v >= 0 && v <= 8)
    {
        slots[slot] = v;
        return 1;
    }
    return 0;
}
KEEP_METHOD(char, Slots_403350, FUN_402610, (int, int))

struct Pair_403590
{
    int a;
    int b;
};

struct Obj_403590
{
    char pad0[0x170];
    Pair_403590 pairs[8];

    char FUN_403590(int i, int a, int b);
};

char Obj_403590::FUN_403590(int i, int a, int b)
{
    pairs[i].a = a;
    pairs[i].b = b;
    return 1;
}
KEEP_METHOD(char, Obj_403590, FUN_403590, (int, int, int))

extern "C" __declspec(dllimport) int __stdcall CancelIo(void *);
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void *);

int FUN_423190(void **h)
{
    if (h)
    {
        CancelIo(*h);
        CloseHandle(*h);
    }
    return 0;
}
KEEP_FUNCTION(FUN_423190)

int FUN_428440(int a, int b, int c, int d)
{
    return FUN_428460(a, b, 0, c, d);
}
KEEP_FUNCTION(FUN_428440)

void FUN_445e10(char *dst, const unsigned short *src)
{
    while (*src)
        *dst++ = (char)*src++;
}
KEEP_FUNCTION(FUN_445e10)

// FUN_449a60 lives in callees_nogl.cpp; this renamed copy keeps the module layout.
void placeholder_449a60(void *dst, const void *src, unsigned int n)
{
    memcpy(dst, src, n);
}
KEEP_FUNCTION(placeholder_449a60)

Obj_44c8d0 *FUN_44c910(int i)
{
    if (i >= 0 && i < g_7d33c4_n)
        return &g_7d33bc_list[i];
    return 0;
}
KEEP_FUNCTION(FUN_44c910)

struct Course_455b80
{
    char pad0[0x5e];
    unsigned char kinds[1];
};
extern Course_455b80 *g_7f1930_k;

int FUN_455b80(int i)
{
    if (!g_7df34c)
        return 0;
    return g_7f1930_k->kinds[i] & 3;
}
KEEP_FUNCTION(FUN_455b80)

void FUN_45ae10()
{
    g_7f195c = 0;
    g_7f1960 = 2;
    g_7f196c = 15;
}
KEEP_FUNCTION(FUN_45ae10)

struct Pair_5b2fe4
{
    int a;
    int b;
};
extern Pair_5b2fe4 g_5b2fe4[];
int FUN_414040();
int FUN_406630_i(int, int);

void FUN_46bbc0(Car_46bbf0 *c)
{
    FUN_406630_i(g_5b2fe4[c->model].a, FUN_414040());
}
KEEP_FUNCTION(FUN_46bbc0)

int FUN_475f70(int, int);
void FUN_476040(int, int, int);

void FUN_476260(int a, int b)
{
    FUN_476040(a, b, FUN_475f70(a, b));
}
KEEP_FUNCTION(FUN_476260)

BlockA0 *FUN_477370()
{
    if (!g_80fb00 || g_64e190 < 0)
        return 0;
    return &g_80fb00[g_64e190];
}
KEEP_FUNCTION(FUN_477370)

struct Race_483e90
{
    char pad0[0xf8];
    Vec3_520bd0 start;
};
extern Race_483e90 *g_79f574_r;

void FUN_483e90(Vec3_520bd0 *out)
{
    *out = g_79f574_r->start;
}
KEEP_FUNCTION(FUN_483e90)

struct Menu_4dd2e0
{
    char pad0[0x34];
    Obj_51bc30 s34;
    char pad3c[0x110];
    Obj_465250 s14c;
    char pad14d[0xa0];
    char b1ed;

    void FUN_4dd2e0();
};

void Menu_4dd2e0::FUN_4dd2e0()
{
    s34.FUN_51bc30();
    s14c.FUN_465250();
    b1ed = 0;
}
KEEP_METHOD(void, Menu_4dd2e0, FUN_4dd2e0, ())

struct Menu_4df6a0
{
    char pad0[0x34];
    List_4eda60 s34;
    char pad40[0x26d0];
    char b2710;

    void FUN_4df6a0();
};

void Menu_4df6a0::FUN_4df6a0()
{
    s34.FUN_4eda60();
    b2710 = 1;
    FUN_4035f0()->FUN_441130();
}
KEEP_METHOD(void, Menu_4df6a0, FUN_4df6a0, ())

struct Bank_84d970
{
    int pad0;
    int *values;
    int pad8[2];
};
extern Bank_84d970 *g_84d970;

int FUN_4f1f10(unsigned int id)
{
    return g_84d970[id >> 16].values[id & 0xffff];
}
KEEP_FUNCTION(FUN_4f1f10)

struct Obj_414710
{
    char pad0[0xd0];
    int level;

    int FUN_414710();
};

int Obj_414710::FUN_414710()
{
    if (level > 10 || level < 0)
        level = 0;
    return level;
}
KEEP_METHOD(int, Obj_414710, FUN_414710, ())

extern int g_7f95a8;

int FUN_44b730()
{
    if (g_7f9460_c.FUN_55a930() && g_7f95a8)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_44b730)

struct Inner_44c9a0
{
    char pad0[0x24];
    int index;
};
extern Inner_44c9a0 *g_7d3188_i;

int FUN_44c9a0()
{
    int k = g_7d3188_i->index;
    if (k == -1)
        return 0x42;
    return g_7d33bc_list[k].pad;
}
KEEP_FUNCTION(FUN_44c9a0)

int FUN_44dc50(int key)
{
    Obj_44c8d0 *o = FUN_44c8d0(key);
    if (o)
        return o->mode->id;
    return g_7d2df4->id;
}
KEEP_FUNCTION(FUN_44dc50)

extern int g_7d675c;
extern int g_7d6760;

void FUN_452cb0(unsigned short a, unsigned short b)
{
    g_63960c_r->rows[b].a[a] = g_7d675c;
}
KEEP_FUNCTION(FUN_452cb0)

void FUN_452d90(unsigned short a, unsigned short b)
{
    g_63960c_r->rows[b].b[a] = g_7d6760;
}
KEEP_FUNCTION(FUN_452d90)

void FUN_452db0(unsigned short a, unsigned short b)
{
    g_7d6760 = g_63960c_r->rows[b].b[a];
}
KEEP_FUNCTION(FUN_452db0)

struct CarFlags_455ae0
{
    char pad0[0x9c];
    char ready;
};

struct Scene_455ae0
{
    char pad0[0x14];
    int count;
    CarFlags_455ae0 *cars[8];
};
extern Scene_455ae0 *g_7d68ac_c;

char FUN_455ae0(int i)
{
    if (g_7d68ac_c && i < g_7d68ac_c->count)
        return g_7d68ac_c->cars[i]->ready;
    return 0;
}
KEEP_FUNCTION(FUN_455ae0)

struct Global_456dc0
{
    char FUN_4568e0(int, int, int);
};
extern Global_456dc0 g_7de418_r;

int FUN_456dc0(int a, int b, int c)
{
    return g_7de418_r.FUN_4568e0(a, b, c) != 0;
}
KEEP_FUNCTION(FUN_456dc0)

extern int g_7f94c8;

int FUN_46c500()
{
    if (g_7f9460_c.FUN_55a930() && g_7f94c8 == 1)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_46c500)

struct Item_4765d0
{
    char pad0[0x14];
    unsigned int key;
};

int __cdecl FUN_4765d0(const void *pa, const void *pb)
{
    unsigned int a = ((const Item_4765d0 *)pa)->key;
    unsigned int b = ((const Item_4765d0 *)pb)->key;
    if (a > b)
        return -1;
    return a != b;
}
KEEP_FUNCTION(FUN_4765d0)

void FUN_487df0(int i)
{
    g_82f5f0[*(int *)g_79f010[i].obj].FUN_4f1e70();
}
KEEP_FUNCTION(FUN_487df0)

extern int g_68dc70;

struct Menu_4c6fb0
{
    char pad0[0x34];
    List_4eda60 s34;
    char pad40[0x30];
    Iface_4c63f0 s70;

    void FUN_4c6fb0();
};

void Menu_4c6fb0::FUN_4c6fb0()
{
    s34.FUN_4eda60();
    s70.v4();
    g_68dc70 = 500;
}
KEEP_METHOD(void, Menu_4c6fb0, FUN_4c6fb0, ())

struct Node_50ad70 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;

    __declspec(dllexport) Node_50ad70();
};
extern char g_5e5aa8[];

Node_50ad70::Node_50ad70()
{
    vtbl = g_5e5aa8;
    kind = 0x13;
    fc = 0;
}

struct Node_50f170 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;

    __declspec(dllexport) Node_50f170();
};
extern char g_5e5e68[];

Node_50f170::Node_50f170()
{
    vtbl = g_5e5e68;
    kind = 0xe;
    fc = 0;
}

struct Node_511370 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;

    __declspec(dllexport) Node_511370();
};
extern char g_5e6010[];

Node_511370::Node_511370()
{
    vtbl = g_5e6010;
    kind = 9;
    fc = 0;
}


struct Vec_446080
{
    char *begin;
    char *last;
    char *end;

    int FUN_446080();
};

int Vec_446080::FUN_446080()
{
    return end - begin;
}
KEEP_METHOD(int, Vec_446080, FUN_446080, ())

