// Model draw request: fills a draw command and submits it.
#include "matching.h"

struct Part_405360;

struct ModelInfo_405360
{
    char pad0[0xc];
    unsigned int partCount;
    char pad10[0x10];
    Part_405360 **parts;
};

struct PartInfo_4056d0
{
    char pad0[0x30];
    int materialCount;
};

struct Material_4056d0
{
    char pad0[0xc];
    int texture;
    char pad10[0x38];
};

struct Part_405360
{
    char pad0[0x18];
    PartInfo_4056d0 *info;
    char pad1c[0x1c];
    Material_4056d0 *materials;
};

struct D3DXMATRIX
{
    float m[4][4];
};

struct Pool_405160
{
    int used;
    int size;
    int usedMatrices;
    int sizeMatrices;
    void *vertices;
    void *indices;
    D3DXMATRIX *matrices;
};
extern Pool_405160 g_864ef8;
extern Pool_405160 g_8612d8;
extern int g_8999b0;

struct Model_4050f0
{
    int f0;
    int f4;
    int matrices;
    unsigned int bank;
    ModelInfo_405360 *info;
    Part_405360 *mesh;
    int f18[3];
    int count;
    int frames;
    Part_405360 *target;
    int blend;
    int flag;
    unsigned int id;
    Pool_405160 *pool;
    int f40;
    short *list;
};

ModelInfo_405360 *FUN_448810(int index);
void FUN_4050f0(Model_4050f0 *o);
void FUN_4052c0();

// NONMATCHING: EXE selects the frame count with a branch where this build uses setle/and
void FUN_405360(int id, int temporary, int list, int count, int frames, int flag)
{
    if (id == -1)
        return;
    unsigned int index = (unsigned int)id & 0xffff;
    ModelInfo_405360 *info = FUN_448810((unsigned int)id >> 16);
    if (index >= info->partCount)
        return;
    Model_4050f0 m;
    m.mesh = &(*info->parts)[index];
    m.count = frames > 0 ? count : 0;
    m.frames = frames;
    m.list = (short *)list;
    m.bank = id & 0xffff0000;
    m.info = info;
    m.matrices = 1;
    m.id = id;
    m.f40 = 1;
    m.target = 0;
    m.flag = flag != 0;
    m.pool = temporary ? &g_864ef8 : &g_8612d8;
    if (g_8999b0)
    {
        g_8999b0 = 0;
        FUN_4050f0(&m);
        FUN_4052c0();
        return;
    }
    FUN_4050f0(&m);
}
KEEP_FUNCTION(FUN_405360)

extern int g_95aecc;



// Draws a model blended towards a second model part.
// NONMATCHING: register allocation of the first part and the zero stores
void FUN_405450(int id, int target, int temporary, int count, int frames)
{
    if (id == -1)
        return;
    unsigned int index = (unsigned int)id & 0xffff;
    ModelInfo_405360 *info = FUN_448810((unsigned int)id >> 16);
    if (index >= info->partCount)
        return;
    Part_405360 *part = &(*info->parts)[index];
    if (target == -1)
        return;
    unsigned int index2 = (unsigned int)target & 0xffff;
    ModelInfo_405360 *info2 = FUN_448810((unsigned int)target >> 16);
    if (index2 >= info2->partCount)
        return;
    Model_4050f0 m;
    Part_405360 *part2 = &(*info2->parts)[index2];
    if (frames <= 0)
        count = 0;
    m.count = count;
    m.info = info2;
    m.mesh = part;
    m.frames = frames;
    m.blend = g_95aecc;
    m.bank = id & 0xffff0000;
    m.matrices = 1;
    m.id = id;
    m.list = 0;
    m.f40 = 1;
    m.target = part2;
    m.flag = 0;
    m.pool = temporary ? &g_864ef8 : &g_8612d8;
    if (g_8999b0)
    {
        g_8999b0 = 0;
        FUN_4050f0(&m);
        FUN_4052c0();
        return;
    }
    FUN_4050f0(&m);
}
KEEP_FUNCTION(FUN_405450)

extern D3DXMATRIX *g_89b564;
extern int g_89b568;
extern int g_89b56c;
void FUN_449a60(void *dst, const void *src, unsigned int n);

// Draws a skinned model with its own bone matrices.
// NONMATCHING: register assignment of the zero, the pool and the bone count
void FUN_405580(int id, int temporary, int count, int frames, const D3DXMATRIX *bones, int boneCount)
{
    if (id == -1)
        return;
    unsigned int index = (unsigned int)id & 0xffff;
    ModelInfo_405360 *info = FUN_448810((unsigned int)id >> 16);
    if (index >= info->partCount)
        return;
    Model_4050f0 m;
    m.mesh = &(*info->parts)[index];
    m.count = 0;
    if (frames > 0)
        m.count = count;
    m.frames = frames;
    m.bank = id & 0xffff0000;
    m.info = info;
    m.id = id;
    m.matrices = boneCount;
    m.list = 0;
    m.f40 = 0;
    m.target = 0;
    m.flag = 0;
    Pool_405160 *pool = temporary ? &g_864ef8 : &g_8612d8;
    m.pool = pool;
    if (pool->usedMatrices + boneCount > pool->sizeMatrices)
        return;
    FUN_449a60(&pool->matrices[pool->usedMatrices], bones, boneCount * sizeof(D3DXMATRIX));
    pool->usedMatrices += boneCount;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = *bones;
    }
    if (g_8999b0)
    {
        g_8999b0 = 0;
        FUN_4050f0(&m);
        FUN_4052c0();
    }
    else
        FUN_4050f0(&m);
    if (--g_89b568 >= 0)
        g_89b564--;
}
KEEP_FUNCTION(FUN_405580)

struct SavedTexture_4056d0
{
    int *slot;
    int value;
};

extern SavedTexture_4056d0 g_8995a0[128];
extern int g_864f14;

// NONMATCHING: EXE unrolls the material loop by four (variable trip count)
void FUN_4056d0(int id, int texture, int count, int frames)
{
    if (id == -1)
        return;
    unsigned int index = (unsigned int)id & 0xffff;
    ModelInfo_405360 *info = FUN_448810((unsigned int)id >> 16);
    if (index >= info->partCount)
        return;
    Part_405360 *part = &(*info->parts)[index];
    Material_4056d0 *materials = part->materials;
    int n = part->info->materialCount;
    int c = g_864f14;
    if (c + n >= 128)
        return;
    for (int i = 0; i < n; i++)
    {
        g_8995a0[c].slot = &materials[i].texture;
        g_8995a0[c].value = materials[i].texture;
        materials[i].texture = texture;
        c++;
    }
    g_864f14 = c;
    FUN_405360(id, 1, 0, count, frames, 0);
}
KEEP_FUNCTION(FUN_4056d0)
