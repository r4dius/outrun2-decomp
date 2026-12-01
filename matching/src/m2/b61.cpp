#include "matching.h"

struct Key_43d4d0
{
    int block;
    int kind;
    short line;
    short pad;
    int fc;
};

struct Track_43d4d0
{
    char pad0[8];
    unsigned int nodes;
    int count;
};

struct Range_43d4d0
{
    unsigned short first;
    unsigned short last;
};

struct Node_43d4d0
{
    char pad0[0x3c];
    unsigned short flags;
    char pad3e[2];
};

extern Track_43d4d0 *g_780140_k[];
extern short *g_780228[];
extern Range_43d4d0 *g_780218_k[];
extern Node_43d4d0 *g_780110_k[];
extern int g_780238;
extern char g_780190;
unsigned short FUN_401810(int block, int index);

inline unsigned short Line_43d4d0(int block, int i)
{
    if (i == -1)
        return 0;
    return (unsigned short)g_780228[block][i];
}

inline unsigned short LineIn_43d4d0(unsigned short *map, int i)
{
    if (i == -1)
        return 0;
    return map[i];
}

#define NEXTLINE_43d4d0(b, i) ((unsigned short)(i == -1 ? 0 : *(unsigned short *)((char *)g_780228[b] + 2 * i)))

inline unsigned short Flags_43d4d0(Node_43d4d0 *nodes, int i)
{
    if (!nodes)
        return 0;
    if (i == -1)
        return 0;
    return nodes[i].flags;
}

// NONMATCHING: register allocation (line spilled, map pointer not kept in edi)
int FUN_43d4d0(Key_43d4d0 *key, int hint, int *first, int *last)
{
    int line = key->line;
    if (line > g_780238 - 1)
        line = g_780238 - 1;
    int block = key->block;
    Track_43d4d0 *t = g_780140_k[block];
    if (!t)
        return 0;
    int n = t->count;
    if (hint >= n)
        hint = -1;
    if (g_780190 || hint == -1)
    {
        *last = g_780218_k[block][line].last;
        *first = g_780218_k[block][line].first;
        return *last - *first + 1;
    }
    unsigned short *map = (unsigned short *)g_780228[block];
    int i;
    if (map[hint] == line)
    {
        for (i = hint; i > 0; i--)
        {
            if (Line_43d4d0(block, i - 1) != line)
                break;
        }
        *first = i;
        for (i = hint; i < n - 1; i++)
        {
            if (Line_43d4d0(block, i + 1) != line)
                break;
        }
        *last = i;
        return *last - *first + 1;
    }
    if (FUN_401810(block, hint) < line)
    {
        for (i = hint + 1; i < n; i++)
        {
            if (LineIn_43d4d0(map, i) == line)
                break;
        }
        if (i >= n)
            return 0;
        *first = i;
        for (; i < n; i++)
        {
            if (Line_43d4d0(block, i) != line)
                break;
        }
        *last = i - 1;
        return *last - *first + 1;
    }
    for (i = hint; i >= 0; i--)
    {
        if (LineIn_43d4d0(map, i) == line)
            break;
    }
    if (i < 0)
        return 0;
    *last = i;
    for (; i >= 0; i--)
    {
        if (Line_43d4d0(block, i) != line)
            break;
    }
    *first = i + 1;
    return *last - *first + 1;
}

// NONMATCHING: line kept in edi, i+1 compare not folded to i == -2
int FUN_43d6e0(Key_43d4d0 *key, int *first, int *last)
{
    int kind = key->kind;
    int block = key->block;
    int line = key->line;
    Track_43d4d0 *t = g_780140_k[block];
    if (!t)
        return 0;
    int n = t->count;
    int i;
    if (kind == 0x64 || kind == 0x66)
    {
        for (i = 0; i < n; i++)
        {
            if (Line_43d4d0(block, i) == line)
                break;
        }
        *first = i;
        for (; i < n - 1; i++)
        {
            if (NEXTLINE_43d4d0(block, i + 1) != line)
                break;
        }
    }
    else if (kind == 0x65 || kind == 0x67)
    {
        for (i = 0; i < n; i++)
        {
            Node_43d4d0 *nodes = g_780110_k[block];
            if (Flags_43d4d0(nodes, i) & 0x400)
            {
                for (; i < n; i++)
                {
                    if (Flags_43d4d0(nodes, i) & 0x800)
                        break;
                }
            }
            if (Line_43d4d0(block, i) == line)
                break;
        }
        *first = i;
        while (i < n - 1)
        {
            Node_43d4d0 *nodes = g_780110_k[block];
            if (Flags_43d4d0(nodes, i) & 0x400)
            {
                for (; i < n; i++)
                {
                    if (Flags_43d4d0(nodes, i) & 0x800)
                        break;
                }
            }
            int j = i + 1;
            if (Line_43d4d0(block, j) != line)
                break;
            i = j;
        }
    }
    else
    {
        for (i = 0; i < n; i++)
        {
            if (Line_43d4d0(block, i) == line)
                break;
        }
        *first = i;
        for (; i < n - 1; i++)
        {
            if (NEXTLINE_43d4d0(block, i + 1) != line)
                break;
        }
    }
    *last = i;
    return *last - *first + 1;
}

int FUN_43d920(int *first, int *last, Key_43d4d0 *key, int hint)
{
    if (!key->block)
        return FUN_43d4d0(key, hint, first, last);
    return FUN_43d6e0(key, first, last);
}

KEEP_FUNCTION(FUN_43d920)

extern unsigned char *g_780100[];

int FUN_43e250(int *out, int i, int block)
{
    if (!((1 << g_780100[block][i]) & 0xf00002))
        return 0;
    if (block == 1)
        return 0;
    Key_43d4d0 key;
    key.block = block;
    key.kind = 0;
    key.line = Line_43d4d0(block, i);
    int first;
    int last;
    int n;
    if (!block)
        n = FUN_43d4d0(&key, i, &first, &last);
    else
        n = FUN_43d6e0(&key, &first, &last);
    if (n <= 1)
        return 0;
    if (i == first)
        return 0;
    *out = i - 1;
    return 1;
}

KEEP_FUNCTION(FUN_43e250)

int FUN_43e300(int *out, int i, int block)
{
    if (!((1 << g_780100[block][i]) & 0xf00002))
        return 0;
    if (block == 1)
        return 0;
    Key_43d4d0 key;
    key.block = block;
    key.kind = 0;
    key.line = Line_43d4d0(block, i);
    int first;
    int last;
    int n;
    if (!block)
        n = FUN_43d4d0(&key, i, &first, &last);
    else
        n = FUN_43d6e0(&key, &first, &last);
    if (n <= 1)
        return 0;
    if (i == last)
        return 0;
    *out = i + 1;
    return 1;
}

KEEP_FUNCTION(FUN_43e300)

struct Vec3_43e6c0
{
    float x, y, z;
};

struct Info_43e6c0
{
    int first;
    int last;
    Vec3_43e6c0 center;
    char pad14[0x24 - 0x14];
    Vec3_43e6c0 v24;
    Vec3_43e6c0 v30;
    Vec3_43e6c0 a;
    Vec3_43e6c0 b;
    float len;
};

struct Node_43e570
{
    Vec3_43e6c0 v0;
    Vec3_43e6c0 vc;
    Vec3_43e6c0 v18;
    Vec3_43e6c0 v24;
    char pad30[0x40 - 0x30];
};

float FUN_40f140(const Vec3_43e6c0 *a, const Vec3_43e6c0 *b);

inline unsigned short MaxLine_43e6c0(int block)
{
    Track_43d4d0 *t = g_780140_k[block];
    if (!t)
        return 0;
    return Line_43d4d0(block, t->count - 1);
}

inline int Lines_43e6c0(int *first, int *last, Key_43d4d0 *key, int hint)
{
    if (!key->block)
        return FUN_43d4d0(key, hint, first, last);
    return FUN_43d6e0(key, first, last);
}

int FUN_43e6c0(Info_43e6c0 *out, Key_43d4d0 *key, int hint)
{
    int block = key->block;
    if (key->line > MaxLine_43e6c0(block))
        key->line = MaxLine_43e6c0(block);
    out->center.z = 0.0f;
    out->center.y = 0.0f;
    out->center.x = 0.0f;
    int n = Lines_43e6c0(&out->first, &out->last, key, hint);
    if (!n)
        return 0;
    if (!g_780110_k[block])
        return 0;
    out->len = FUN_40f140(&out->a, &out->b);
    return 1;
}

KEEP_FUNCTION(FUN_43e6c0)

void FUN_40ef10(Vec3_43e6c0 *a, const Vec3_43e6c0 *b);
void FUN_40f050(Vec3_43e6c0 *out, const Vec3_43e6c0 *v, float s);

// NONMATCHING: the node table lands in edx instead of ecx and the last-node address is formed earlier (0.90)
int FUN_43e570(Info_43e6c0 *out, Key_43d4d0 *key, int hint)
{
    Node_43e570 *nodes;
    int block = key->block;
    if (key->line > MaxLine_43e6c0(block))
        key->line = MaxLine_43e6c0(block);
    out->center.z = 0.0f;
    out->center.y = 0.0f;
    out->center.x = 0.0f;
    int n = Lines_43e6c0(&out->first, &out->last, key, hint);
    if (!n)
        return 0;
    nodes = (Node_43e570 *)g_780110_k[block];
    if (!nodes)
        return 0;
    Node_43e570 *nf = &nodes[out->first];
    Node_43e570 *nl = &nodes[out->last];
    out->v24.x = nf->v0.x;
    out->v24.y = nf->v0.y;
    out->v24.z = nf->v0.z;
    out->v30.x = nl->vc.x;
    out->v30.y = nl->vc.y;
    out->v30.z = nl->vc.z;
    out->b.x = nl->v18.x;
    out->b.y = nl->v18.y;
    out->b.z = nl->v18.z;
    out->a.x = nf->v24.x;
    out->a.y = nf->v24.y;
    out->a.z = nf->v24.z;
    FUN_40ef10(&out->center, &out->v24);
    FUN_40ef10(&out->center, &out->v30);
    FUN_40ef10(&out->center, &out->b);
    FUN_40ef10(&out->center, &out->a);
    FUN_40f050(&out->center, &out->center, 0.25f);
    out->len = FUN_40f140(&out->a, &out->b);
    return 1;
}

KEEP_FUNCTION(FUN_43e570)

// NONMATCHING: block/index land in edi/esi swapped and the node addresses are formed in another order (0.71)
int FUN_43e0d0(int *out, int i, int block)
{
    if (block == 1)
        return 0;
    short line = i == -1 ? 0 : g_780228[block][i];
    if (line <= 0)
        return 0;
    int step;
    int bit = 1 << g_780100[block][i];
    if (bit & 0xf00002)
    {
        Key_43d4d0 key;
        key.block = block;
        key.kind = 0;
        key.line = line;
        int first;
        int last;
        step = Lines_43e6c0(&first, &last, &key, i);
        key.line = line - 1;
        if (step != Lines_43e6c0(&first, &last, &key, i))
            return 0;
    }
    else
    {
        if (!(bit & 0x3b00))
            return 0;
        if ((unsigned int)i <= 0)
            return 0;
        if (FUN_401810(block, i - 1) != line - 1)
            return 0;
        step = 1;
    }
    Node_43e570 **pn = (Node_43e570 **)&g_780110_k[block];
    if (!*pn)
        return 0;
    Node_43e570 *a = &(*pn)[i];
    int j = i - step;
    Node_43e570 *b = &(*pn)[j];
    if (FUN_40f140(&b->v0, &a->v24) > 0.5f)
        return 0;
    if (FUN_40f140(&b->vc, &a->v18) > 0.5f)
        return 0;
    *out = j;
    return 1;
}

KEEP_FUNCTION(FUN_43e0d0)

struct Info_43e3b0
{
    int first;
    int last;
    Vec3_43e6c0 center;
    float yaw;
    char f18[0x24 - 0x18];
    Vec3_43e6c0 v24;
    Vec3_43e6c0 v30;
    Vec3_43e6c0 a;
    Vec3_43e6c0 b;
    float len;
};

char *FUN_44bed0(int sel);
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_43e6c0 *out, const Vec3_43e6c0 *v);
short FUN_43d340(int row, int i);
float __fastcall FUN_4493a0(int);
void FUN_43d390(int row, int i, void *out);
void FUN_40a010();

// NONMATCHING: the reload of out->first is scheduled before the len store (0.99)
int FUN_43e3b0(Info_43e3b0 *out, Key_43d4d0 *key, int hint)
{
    int block = key->block;
    out->center.z = 0.0f;
    out->center.y = 0.0f;
    out->center.x = 0.0f;
    if (Lines_43e6c0(&out->first, &out->last, key, hint) <= 0)
        return 0;
    Node_43e570 *nodes = (Node_43e570 *)g_780110_k[block];
    if (!nodes)
        return 0;
    FUN_409f90(FUN_44bed0(block));
    Vec3_43e6c0 p[4];
    p[0].x = nodes[out->first].v0.x;
    p[0].y = nodes[out->first].v0.y;
    p[0].z = nodes[out->first].v0.z;
    p[1].x = nodes[out->last].vc.x;
    p[1].y = nodes[out->last].vc.y;
    p[1].z = nodes[out->last].vc.z;
    p[2].x = nodes[out->last].v18.x;
    p[2].y = nodes[out->last].v18.y;
    p[2].z = nodes[out->last].v18.z;
    p[3].x = nodes[out->first].v24.x;
    p[3].y = nodes[out->first].v24.y;
    p[3].z = nodes[out->first].v24.z;
    FUN_40a7d0(&out->v24, &p[0]);
    FUN_40a7d0(&out->v30, &p[1]);
    FUN_40a7d0(&out->b, &p[2]);
    FUN_40a7d0(&out->a, &p[3]);
    FUN_40ef10(&out->center, &out->v24);
    FUN_40ef10(&out->center, &out->v30);
    FUN_40ef10(&out->center, &out->b);
    FUN_40ef10(&out->center, &out->a);
    FUN_40f050(&out->center, &out->center, 0.25f);
    out->yaw = FUN_4493a0(FUN_43d340(out->first, block)) * 9.58738019e-05f;
    out->len = FUN_40f140(&out->a, &out->b);
    FUN_43d390(out->first, block, out->f18);
    FUN_40a010();
    return 1;
}

KEEP_FUNCTION(FUN_43e3b0)

// NONMATCHING: the EXE leaves a dead lea of the node-table slot and names eax/ecx/edx differently (0.90)
int FUN_43df20(int *out, int i, int block)
{
    if (block == 1)
        return 0;
    short line = i == -1 ? 0 : g_780228[block][i];
    if (line >= MaxLine_43e6c0(block))
        return 0;
    int step;
    int bit = 1 << g_780100[block][i];
    if (bit & 0xf00002)
    {
        Key_43d4d0 key;
        key.block = block;
        key.kind = 0;
        key.line = line;
        int first;
        int last;
        step = Lines_43e6c0(&first, &last, &key, i);
        key.line = line + 1;
        if (step != Lines_43e6c0(&first, &last, &key, i))
            return 0;
    }
    else
    {
        if (!(bit & 0x3b00))
            return 0;
        Track_43d4d0 *t = g_780140_k[block];
        if (!t)
            return 0;
        if ((unsigned int)i >= t->nodes - 1)
            return 0;
        if (FUN_401810(block, i + 1) != line + 1)
            return 0;
        step = 1;
    }
    Node_43e570 *&nodes = (Node_43e570 *&)g_780110_k[block];
    if (!nodes)
        return 0;
    Node_43e570 *a = &nodes[i];
    int j = i + step;
    Node_43e570 *b = &nodes[j];
    if (FUN_40f140(&a->v0, &b->v24) > 0.5f)
        return 0;
    if (FUN_40f140(&a->vc, &b->v18) > 0.5f)
        return 0;
    *out = j;
    return 1;
}

KEEP_FUNCTION(FUN_43df20)
