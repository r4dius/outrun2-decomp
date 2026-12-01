// flags: /O2 /Ob1 /Gy /arch:SSE
// Accessors compiled without whole program optimisation.
#include "matching.h"
#include <stdlib.h>

extern char g_850b04;

struct Alloc_440cd0
{
    void *data;
    int kind;
};
void FUN_440d10(int);
int FUN_440d30();

extern int g_84b920[];
extern int g_7b11bc;
extern int g_7b11a8[];

int FUN_4ef4d0(int i)
{
    return g_84b920[i];
}

int FUN_440d30()
{
    int v = g_7b11a8[g_7b11bc];
    g_7b11bc--;
    return v;
}

bool FUN_4f53b0()
{
    if (g_850b04)
        return true;
    return false;
}

void FUN_440cd0(Alloc_440cd0 **pp)
{
    Alloc_440cd0 *a = *pp;
    if (a)
    {
        if (a->kind == 2 || a->kind == 3)
            FUN_440d10(1);
        else
            FUN_440d10(0);
        free(a->data);
        FUN_440d30();
        *pp = 0;
    }
}

extern int g_957aa0;
extern int g_957a6c[];

int FUN_42e030(int i)
{
    if (i == -1)
        i = g_957aa0;
    return g_957a6c[i];
}

KEEP_FUNCTION(FUN_42e030)

extern int g_95b224;

void FUN_42e0b0()
{
    if (g_95b224 == 0)
        g_95b224 = 1;
}

extern char g_7d68d4;

void FUN_454220(char value)
{
    g_7d68d4 = value;
}

KEEP_FUNCTION(FUN_454220)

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

int Obj_4461d0::FUN_4461c0()
{
    return items[index].second;
}

KEEP_METHOD(int, Obj_4461d0, FUN_4461c0, ())

extern unsigned char *g_79f5ec_bytes;

unsigned int FUN_4afb60()
{
    return (*g_79f5ec_bytes >> 3) & 1;
}

unsigned int FUN_4afb90()
{
    return (*g_79f5ec_bytes >> 4) & 1;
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

void *FUN_44bdb0()
{
    if (!g_7d3188_obj)
        return 0;
    return (void *)g_7d3188_obj->a14->a3c;
}

extern int g_78024c;

int FUN_43f960()
{
    int r = 0;
    if (g_78024c == 2 || g_78024c == 3)
        r = 1;
    return r;
}

KEEP_FUNCTION(FUN_43f960)

struct Obj_445ee0
{
    char pad[0x24];
    char value;

    int FUN_445ee0();
};

int Obj_445ee0::FUN_445ee0()
{
    return value == 0;
}

KEEP_METHOD(int, Obj_445ee0, FUN_445ee0, ())

struct Block48
{
    char bytes[0x48];
};
extern Block48 g_7c2800[];

Block48 *FUN_448810(int i)
{
    return &g_7c2800[i];
}

KEEP_FUNCTION(FUN_448810)

extern int g_842880;

int FUN_4b6f20()
{
    return g_842880;
}

// A caller outside link-time code generation keeps the Screen_4429b0 constructor a plain
// __thiscall (the EXE's form); with only the factory 4434c0 calling it, LTCG passes this on the stack.
struct Screen_4429b0
{
    char bytes[0x2980];

    Screen_4429b0();
};

void *matching_new_4429b0()
{
    return new Screen_4429b0;
}
