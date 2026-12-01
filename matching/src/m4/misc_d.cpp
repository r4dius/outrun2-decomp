// Small helpers: music restart, table lookups and message peeking.
#include "matching.h"

struct SoundBank;
long FUN_412880(SoundBank *bank, int index);
void FUN_42fba0(int track);
extern SoundBank *g_95b24c_bank;

int FUN_401000(int unused, int track, int unused2)
{
    if (g_95b24c_bank)
        FUN_412880(g_95b24c_bank, -1);
    FUN_42fba0(track);
    return 1;
}
KEEP_FUNCTION(FUN_401000)

struct Unknown_430200
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Counted_430200
{
    int pad0[2];
    unsigned int count;
};

struct Alloc_440cd0;
void FUN_440cd0(Alloc_440cd0 **pp);
int FUN_411a50(void *handle);

struct Entry_42dfb0
{
    int state;
    Counted_430200 *info;
    Unknown_430200 **objects;
    int padc;
    void *memory;
    int mode;
    Alloc_440cd0 *alloc;
    char pad1c[0x10];
};
extern Entry_42dfb0 g_956d88[0x4b];

// NONMATCHING: the EXE function carries embedded marker bytes; defined for its esi convention
int FUN_430200(Entry_42dfb0 *e)
{
    if (e->state)
    {
        if (e->objects)
        {
            for (unsigned int i = 0; i < e->info->count; i++)
            {
                if (e->objects[i])
                {
                    e->objects[i]->Release();
                    e->objects[i] = 0;
                }
            }
            e->objects = 0;
        }
        if (e->alloc)
        {
            FUN_440cd0(&e->alloc);
            e->info = 0;
            e->alloc = 0;
        }
        if (e->memory)
            FUN_411a50(e->memory);
        e->state = 0;
        e->mode = 3;
    }
    return 0;
}

int FUN_42dfb0(int index)
{
    if (index >= 0x4b)
        return 0;
    return FUN_430200(&g_956d88[index]);
}
KEEP_FUNCTION(FUN_42dfb0)

void FUN_42dfd0()
{
    for (int i = 0; i < 0x4b; i++)
    {
        Entry_42dfb0 *e = &g_956d88[i];
        if (e == &g_956d88[0] || e == &g_956d88[3] || e == &g_956d88[51] || e == &g_956d88[44] ||
            e == &g_956d88[23] || e == &g_956d88[72])
            continue;
        FUN_430200(e);
    }
}
KEEP_FUNCTION(FUN_42dfd0)

struct Object_424c60
{
    char pad[0x68];
    int key;
};
int FUN_44dc50(int key);

int FUN_424c60(Object_424c60 *o)
{
    int kind = FUN_44dc50(o->key);
    if (kind == 0x1e || kind == 0x2d)
        return 1;
    return 0;
}


struct Reader_491860
{
    int pos;
    int pad4[2];
    char *data;

    void FUN_491860(char *dst, int count);
};

// NONMATCHING: EXE takes the reader in esi (caller FUN_432d50 not built yet)
bool FUN_433300(Reader_491860 *r)
{
    short skip;
    r->FUN_491860((char *)&skip, 2);
    return r->data[r->pos] == 0x12;
}
