// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Fixed-function emulation: vertex shader keys, token assembly and the
// vertex shader / declaration cache.
#include "matching.h"

struct VertexElement_40dfd0
{
    unsigned short Stream;
    unsigned short Offset;
    unsigned char Type;
    unsigned char Method;
    unsigned char Usage;
    unsigned char UsageIndex;
};

struct Stage_40de10
{
    unsigned int flags;
    int pad4[3];
    int index;
};

struct Material_40de10
{
    int f0;
    unsigned int flags;
    Stage_40de10 stages[4];
};

struct Mesh_40de10
{
    char pad0[0x20];
    unsigned int fvf;
    int pad24;
    int kind;
};

struct ShaderEntry_40f4e0
{
    void *shader;
    void *decl;
    int kind;
    unsigned int key;
    int pad10;
    int flag;
};

struct Unknown_40f650
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct CacheSlot_40f4e0
{
    unsigned int hash;
    int kind;
    unsigned int key;
    void *shader;
    void *decl;
    int refs;
};

struct ShaderCache_40f4e0
{
    CacheSlot_40f4e0 slots[256];
    int count;
    int peak;
};

struct Buffer_40f4e0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual void *__stdcall GetBufferPointer();
};

struct Device_40f4e0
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
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual void v83();
    virtual void v84();
    virtual void v85();
    virtual long __stdcall CreateVertexDeclaration(const VertexElement_40dfd0 *elements, void **decl);
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void v90();
    virtual long __stdcall CreateVertexShader(const unsigned int *tokens, void **shader);
    virtual long __stdcall SetVertexShader(void *shader);
};

extern Device_40f4e0 *g_89bd60;
extern ShaderCache_40f4e0 g_95c058;
extern const unsigned int *g_74209c[];
extern unsigned int g_98afe0[];
extern int g_89edbc;
extern int g_89edd4;
extern const VertexElement_40dfd0 g_625c10[];
extern const VertexElement_40dfd0 g_625be0[];

void FUN_440d50(int state);
int FUN_440d70();
unsigned int FUN_43a6f0(int seed, const void *data, int size);
long __stdcall FUN_4393ee(unsigned int fvf, VertexElement_40dfd0 *elements);
long __stdcall FUN_439382(const unsigned int *tokens, int colorCode, const char *comments, Buffer_40f4e0 **out);

struct Lock_40f4e0
{
    int state;

    Lock_40f4e0()
    {
        FUN_440d50(0);
    }
    ~Lock_40f4e0()
    {
        FUN_440d70();
    }
};

struct Entry_40dfd0;
bool FUN_40dfd0(const Entry_40dfd0 *e, unsigned int value);

void FUN_40e010(Stage_40de10 *stage, int *op, int *count, const VertexElement_40dfd0 *decl, int kind)
{
    *op = 0;
    *count = 0;
    if (stage->index < 0)
        return;
    unsigned int flags = stage->flags;
    unsigned int mode = flags & 0x3ff;
    if (mode & 0x8e)
    {
        if (mode & 0x80)
        {
            *op = 0xc;
            *count = 2;
            return;
        }
        if (mode & 2)
        {
            *op = 0xb;
            *count = 2;
            return;
        }
        if (mode & 8)
        {
            *op = 0xb;
            *count = 2;
            return;
        }
        *op = 9;
        *count = 1;
        return;
    }
    if (kind == 2)
    {
        switch (flags >> 28)
        {
        case 1:
            if (FUN_40dfd0((const Entry_40dfd0 *)decl, 1))
                *op = 6;
            return;
        case 2:
            if (FUN_40dfd0((const Entry_40dfd0 *)decl, 2))
                *op = 7;
            return;
        case 3:
            if (FUN_40dfd0((const Entry_40dfd0 *)decl, 3))
                *op = 8;
            return;
        default:
            if (FUN_40dfd0((const Entry_40dfd0 *)decl, 0))
                *op = 5;
            return;
        }
    }
    switch (flags >> 28)
    {
    case 1:
        if (FUN_40dfd0((const Entry_40dfd0 *)decl, 1))
            *op = 2;
        return;
    case 2:
        if (FUN_40dfd0((const Entry_40dfd0 *)decl, 2))
            *op = 3;
        return;
    case 3:
        if (FUN_40dfd0((const Entry_40dfd0 *)decl, 3))
            *op = 4;
        return;
    default:
        if (FUN_40dfd0((const Entry_40dfd0 *)decl, 0))
            *op = 1;
        return;
    }
}

// NONMATCHING: EXE keeps the stage addresses in a different order for the flag merge
void FUN_40de10(Mesh_40de10 *mesh, Material_40de10 *m, unsigned int *key, const VertexElement_40dfd0 *decl)
{
    int kind = mesh->kind;
    unsigned int fvf = mesh->fvf;
    unsigned int flags = m->flags & 0xff;
    *key = 0;
    if (kind == 2)
    {
        *key = 1;
    }
    else
    {
        unsigned int p = fvf & 0x400e;
        if (p == 6)
            *key = 2;
        else if (p == 8)
            *key = 3;
        else
            *key = p == 0xa ? 4 : 0;
    }
    if (fvf & 0x40)
    {
        if (kind == 2)
            *key = (*key & ~8) | 0x10;
        else
            *key = (*key & ~0x10) | 8;
    }
    else
    {
        *key &= ~0x18;
    }
    unsigned int modes = (m->stages[3].flags | m->stages[1].flags | m->stages[0].flags | m->stages[2].flags) & 0x3ff;
    int lit = (flags & 1) || (modes & 1) ? 1 : 0;
    if ((modes & 0x80) && (m->flags & 0x18000000) == 0x18000000)
        lit = 0;
    if (flags & 4)
    {
        if (lit)
            *key = (*key & ~0x180) | 0x60;
        else
            *key = (*key & ~0x1a0) | 0x40;
    }
    else
    {
        if (lit)
            *key = (*key & ~0x1c0) | 0x20;
        else
            *key &= ~0x1e0;
    }
    int count;
    int op;
    FUN_40e010(&m->stages[0], &op, &count, decl, kind);
    *key = (*key & 0xffff81ff) | ((((count & 3) << 4) | (op & 0xf)) << 9);
    FUN_40e010(&m->stages[1], &op, &count, decl, kind);
    *key = (*key & 0xffe07fff) | ((((count & 3) << 4) | (op & 0xf)) << 15);
    FUN_40e010(&m->stages[2], &op, &count, decl, kind);
    *key = (*key & 0xf81fffff) | ((((count & 3) << 4) | (op & 0xf)) << 21);
}

struct Fragment_40e140
{
    const unsigned int *body;
    const unsigned int *decl;
};
extern Fragment_40e140 g_73f004[8];
extern Fragment_40e140 g_73f02c[4];
extern const unsigned int *g_73f044[16];
extern Fragment_40e140 g_73f068[16];
extern const unsigned int *g_73f0d0[4];
extern const unsigned int *g_73f0e0[4];
extern const unsigned int *g_73f0f0[4];
extern const unsigned int *g_73f100;
extern const unsigned int *g_73f104;
extern const unsigned int *g_73f108;
extern const unsigned int g_621648[];

// NONMATCHING: register allocation of the two fragment counts differs (edi/esi vs ebx/edi)
void FUN_40e140(unsigned int *pkey, unsigned int *out)
{
    const unsigned int *decls[12];
    const unsigned int *bodies[136];
    unsigned int key = *pkey;
    bodies[0] = g_73f004[key & 7].body;
    decls[0] = g_73f004[key & 7].decl;
    bodies[1] = g_73f02c[(key >> 3) & 3].body;
    decls[1] = g_73f02c[(key >> 3) & 3].decl;
    bodies[2] = g_73f044[(key >> 5) & 0xf];
    int nd = 2;
    int nb = 3;
    unsigned int t0 = (key >> 9) & 0xf;
    unsigned int m;
    if (t0)
    {
        m = (key >> 13) & 3;
        nd = 3;
        if (m == 0)
        {
            bodies[3] = g_73f068[t0].body;
            decls[2] = g_73f068[t0].decl;
            bodies[4] = g_73f100;
        }
        else
        {
            bodies[3] = g_73f068[t0].body;
            decls[2] = g_73f068[t0].decl;
            bodies[4] = g_73f0d0[m];
        }
        nb = 5;
    }
    unsigned int t = (key >> 15) & 0xf;
    if (t)
    {
        m = (key >> 19) & 3;
        if (m == 0)
        {
            if (t != t0)
            {
                bodies[nb++] = g_73f068[t].body;
                decls[nd++] = g_73f068[t].decl;
            }
            bodies[nb] = g_73f104;
        }
        else
        {
            bodies[nb++] = g_73f068[t].body;
            decls[nd++] = g_73f068[t].decl;
            bodies[nb] = g_73f0e0[m];
        }
        nb++;
    }
    t = (key >> 21) & 0xf;
    if (t)
    {
        m = (key >> 25) & 3;
        if (m == 0)
        {
            if (t != t0)
            {
                bodies[nb++] = g_73f068[t].body;
                decls[nd++] = g_73f068[t].decl;
            }
            bodies[nb] = g_73f108;
        }
        else
        {
            bodies[nb++] = g_73f068[t].body;
            decls[nd++] = g_73f068[t].decl;
            bodies[nb] = g_73f0f0[m];
        }
        nb++;
    }
    bodies[nb++] = g_621648;
    int n = 0;
    int i;
    const unsigned int *p;
    for (i = 0; i < nd; i++)
    {
        for (p = decls[i] + 1; *p != 0xffff; p++)
            n++;
    }
    for (i = 0; i < nb; i++)
    {
        for (p = bodies[i] + 1; *p != 0xffff; p++)
            n++;
    }
    out[0] = 0xfffe0101;
    out[n + 1] = 0xffff;
    unsigned int *dst = out + 1;
    for (int j = 0; j < nd; j++)
    {
        for (p = decls[j] + 1; *p != 0xffff; p++)
            *dst++ = *p;
    }
    for (int k = 0; k < nb; k++)
    {
        for (p = bodies[k] + 1; *p != 0xffff; p++)
            *dst++ = *p;
    }
}

// NONMATCHING: EXE keeps a stack slot for the lock and resets the EH state before the unlock
void *__stdcall FUN_40f4e0(ShaderCache_40f4e0 *cache, const VertexElement_40dfd0 *elements, const unsigned int *tokens,
                           unsigned int key, void **decl, int kind)
{
    Lock_40f4e0 lock;
    int n = 0;
    const unsigned int *p = tokens;
    while (*p != 0xffff)
    {
        p++;
        n++;
    }
    unsigned int hash = FUN_43a6f0(1, tokens, n * 4);
    int i;
    for (i = 0; i < cache->count; i++)
    {
        if (cache->slots[i].key == key && cache->slots[i].kind == kind && cache->slots[i].hash == hash)
        {
            cache->slots[i].refs++;
            *decl = cache->slots[i].decl;
            return cache->slots[i].shader;
        }
    }
    CacheSlot_40f4e0 *s = &cache->slots[i];
    s->kind = kind;
    s->key = key;
    s->hash = hash;
    s->refs = 1;
    g_89bd60->CreateVertexDeclaration(elements, &s->decl);
    *decl = s->decl;
    if (g_89bd60->CreateVertexShader(tokens, &s->shader))
    {
        Buffer_40f4e0 *text = 0;
        FUN_439382(tokens, 0, 0, &text);
        text->GetBufferPointer();
        text->Release();
    }
    cache->count++;
    if (cache->count > cache->peak)
        cache->peak = cache->count;
    return s->shader;
}

void FUN_40fe30(const VertexElement_40dfd0 *elements, ShaderEntry_40f4e0 *entry, Mesh_40de10 *mesh, Material_40de10 *m)
{
    entry->kind = 1;
    int flag = 1;
    if (!g_89edbc || g_89edd4)
        flag = 0;
    entry->flag = flag;
    FUN_40de10(mesh, m, &entry->key, elements);
    FUN_40e140(&entry->key, g_98afe0);
    entry->shader = FUN_40f4e0(&g_95c058, elements, g_98afe0, entry->key, &entry->decl, entry->kind);
}

void FUN_40fe90(unsigned int fvf, int kind, ShaderEntry_40f4e0 *entry)
{
    VertexElement_40dfd0 elements[65];
    FUN_4393ee(fvf, elements);
    entry->kind = kind;
    entry->key = 0xffffffff;
    entry->flag = 1;
    entry->shader = FUN_40f4e0(&g_95c058, elements, g_74209c[kind], 0xffffffff, &entry->decl, kind);
}

int FUN_411380(VertexElement_40dfd0 *e, unsigned short stream, unsigned char type, unsigned short offset,
               unsigned char method, unsigned char usage, unsigned char index)
{
    e->Stream = stream;
    e->Offset = offset;
    e->Method = method;
    e->Usage = usage;
    e->Type = type;
    e->UsageIndex = index;
    switch (type)
    {
    case 2:
        return 0xc;
    case 1:
        return 8;
    case 0:
    case 4:
        return 4;
    default:
        return 0;
    }
}

// NONMATCHING: EXE frame is 0x1c bytes larger and keeps the type in memory
void FUN_40fee0(int kind, unsigned int fvf, ShaderEntry_40f4e0 *entry)
{
    VertexElement_40dfd0 elements[65];
    FUN_4393ee(fvf, elements);
    int i = 0;
    while (elements[i].Stream != 0xff)
        i++;
    elements[i].Stream = 1;
    elements[i].Offset = 0;
    elements[i].Type = 2;
    elements[i].Method = 0;
    elements[i].Usage = 0;
    elements[i].UsageIndex = 1;
    i++;
    elements[i].Stream = 1;
    elements[i].Offset = 0xc;
    elements[i].Type = 2;
    elements[i].Method = 0;
    elements[i].Usage = 3;
    elements[i].UsageIndex = 1;
    i++;
    int offset = 0x18;
    if (fvf & 0x40)
    {
        elements[i].Stream = 1;
        elements[i].Offset = 0x18;
        elements[i].Type = 4;
        elements[i].Method = 0;
        elements[i].Usage = 0xa;
        elements[i].UsageIndex = 1;
        offset = 0x1c;
        i++;
    }
    switch (fvf & 0xf00)
    {
    case 0x100:
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 1);
        break;
    case 0x200:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 2);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 3);
        break;
    case 0x300:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 3);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 5);
        break;
    case 0x400:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 5);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 6);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 7);
        break;
    }
    elements[i].Stream = 0xff;
    elements[i].Offset = 0;
    elements[i].Type = 0x11;
    elements[i].Method = 0;
    elements[i].Usage = 0;
    elements[i].UsageIndex = 0;
    entry->flag = 1;
    entry->kind = kind;
    entry->key = 0xffffffff;
    entry->shader = FUN_40f4e0(&g_95c058, elements, g_74209c[kind], 0xffffffff, &entry->decl, kind);
}

void FUN_410100(ShaderEntry_40f4e0 *entry)
{
    entry->kind = 2;
    entry->key = 0xffffffff;
    entry->flag = 1;
    entry->shader = FUN_40f4e0(&g_95c058, g_625c10, g_74209c[2], 0xffffffff, &entry->decl, 2);
}

void FUN_410140(ShaderEntry_40f4e0 *entry)
{
    entry->kind = 3;
    entry->key = 0xffffffff;
    entry->flag = 1;
    entry->shader = FUN_40f4e0(&g_95c058, g_625be0, g_74209c[3], 0xffffffff, &entry->decl, 3);
}

void FUN_410180(Mesh_40de10 *mesh, Material_40de10 *m, ShaderEntry_40f4e0 *entry)
{
    VertexElement_40dfd0 elements[65];
    FUN_4393ee(mesh->fvf, elements);
    FUN_40fe30(elements, entry, mesh, m);
}

// NONMATCHING: EXE keeps the FVF in memory and zero in ebx
void FUN_4101c0(Mesh_40de10 *mesh, Material_40de10 *m, ShaderEntry_40f4e0 *entry)
{
    VertexElement_40dfd0 elements[65];
    unsigned int fvf = mesh->fvf;
    FUN_4393ee(fvf, elements);
    int i = 0;
    while (elements[i].Stream != 0xff)
        i++;
    elements[i].Stream = 1;
    elements[i].Offset = 0;
    elements[i].Type = 2;
    elements[i].Method = 0;
    elements[i].Usage = 0;
    elements[i].UsageIndex = 1;
    i++;
    elements[i].Stream = 1;
    elements[i].Offset = 0xc;
    elements[i].Type = 2;
    elements[i].Method = 0;
    elements[i].Usage = 3;
    elements[i].UsageIndex = 1;
    i++;
    int offset = 0x18;
    if (fvf & 0x40)
    {
        elements[i].Stream = 1;
        elements[i].Offset = 0x18;
        elements[i].Type = 4;
        elements[i].Method = 0;
        elements[i].Usage = 0xa;
        elements[i].UsageIndex = 1;
        offset = 0x1c;
        i++;
    }
    switch (fvf & 0xf00)
    {
    case 0x100:
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        break;
    case 0x200:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 5);
        break;
    case 0x300:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 5);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 6);
        break;
    case 0x400:
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 4);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 5);
        offset += FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 6);
        FUN_411380(&elements[i++], 1, 1, offset, 0, 5, 7);
        break;
    }
    elements[i].Stream = 0xff;
    elements[i].Offset = 0;
    elements[i].Type = 0x11;
    elements[i].Method = 0;
    elements[i].Usage = 0;
    elements[i].UsageIndex = 0;
    FUN_40fe30(elements, entry, mesh, m);
}

void FUN_4104d0(Mesh_40de10 *mesh, int kind, ShaderEntry_40f4e0 *entry, Material_40de10 *m)
{
    int meshKind = mesh->kind;
    unsigned int fvf = mesh->fvf;
    switch (kind)
    {
    case 10:
        if (fvf & 0x100)
            FUN_40fe90(fvf, 10, entry);
        else
            FUN_40fe90(fvf, 11, entry);
        return;
    case 1:
        if (meshKind == 2)
            FUN_4101c0(mesh, m, entry);
        else
            FUN_410180(mesh, m, entry);
        return;
    case 2:
        FUN_410100(entry);
        return;
    case 3:
        FUN_410140(entry);
        return;
    case 5:
        if (fvf & 0x40)
        {
            if (meshKind == 2)
                FUN_40fee0(7, fvf, entry);
            else if (fvf & 0x200)
                FUN_40fe90(fvf, 6, entry);
            else
                FUN_40fe90(fvf, 0xd, entry);
        }
        else if (fvf & 0x200)
        {
            FUN_40fe90(fvf, 5, entry);
        }
        else
        {
            FUN_40fe90(fvf, 0xc, entry);
        }
        return;
    }
    VertexElement_40dfd0 elements[65];
    FUN_4393ee(fvf, elements);
    entry->kind = kind;
    entry->key = 0xffffffff;
    entry->flag = 1;
    entry->shader = FUN_40f4e0(&g_95c058, elements, g_74209c[kind], 0xffffffff, &entry->decl, kind);
}

struct Part_4103f0
{
    char pad0[0xc];
    ShaderEntry_40f4e0 *entries;
    char pad10[0x8];
    struct Layout_4103f0 *layout;
    char pad1c[0x14];
    Mesh_40de10 *meshes;
    Material_40de10 *materials;
    char pad38[4];
};

struct Layout_4103f0
{
    char pad0[0x24];
    int groups;
    int pad28;
    int materials;
};

struct Parts_4103f0
{
    Part_4103f0 *parts;
};

struct Model_4103f0
{
    char pad0[0xc];
    unsigned int partCount;
    char pad10[0x10];
    Parts_4103f0 *parts;
};

Model_4103f0 *FUN_448810(int index);

// NONMATCHING: load scheduling of the part fields differs
int FUN_4103f0(unsigned int id, int kind)
{
    g_89bd60->SetVertexShader(0);
    unsigned int index = id & 0xffff;
    Model_4103f0 *model = FUN_448810(id >> 16);
    if (index >= model->partCount)
        return 0;
    Part_4103f0 *part = &model->parts->parts[index];
    int groups = part->layout->groups;
    int materials = part->layout->materials;
    Mesh_40de10 *mesh = part->meshes;
    for (int g = 0; g < groups; g++)
    {
        for (int j = 0; j < materials; j++)
            FUN_4104d0(&mesh[g], kind, &part->entries[g * materials + j], &part->materials[j]);
    }
    return 1;
}
KEEP_FUNCTION(FUN_4103f0)

void FUN_40f650(ShaderCache_40f4e0 *cache)
{
    g_89bd60->SetVertexShader(0);
    for (int i = 0; i < cache->count; i++)
    {
        if (cache->slots[i].shader)
        {
            ((Unknown_40f650 *)cache->slots[i].shader)->Release();
            cache->slots[i].shader = 0;
        }
        if (cache->slots[i].decl)
        {
            ((Unknown_40f650 *)cache->slots[i].decl)->Release();
            cache->slots[i].decl = 0;
        }
    }
}

void FUN_40fd70(Mesh_40de10 *mesh, Material_40de10 *m, ShaderEntry_40f4e0 *entry)
{
    switch (mesh->kind)
    {
    case 1:
        entry->kind = 2;
        entry->key = 0xffffffff;
        entry->flag = 1;
        entry->shader = FUN_40f4e0(&g_95c058, g_625c10, g_74209c[2], 0xffffffff, &entry->decl, 2);
        return;
    case 2:
        FUN_4101c0(mesh, m, entry);
        return;
    case 3:
        entry->kind = 3;
        entry->key = 0xffffffff;
        entry->flag = 1;
        entry->shader = FUN_40f4e0(&g_95c058, g_625be0, g_74209c[3], 0xffffffff, &entry->decl, 3);
        return;
    }
    VertexElement_40dfd0 elements[65];
    FUN_4393ee(mesh->fvf, elements);
    FUN_40fe30(elements, entry, mesh, m);
}
