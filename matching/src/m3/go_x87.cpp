// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <string.h>

struct D3DXMATRIX
{
    float m[16];
};

struct __declspec(align(16)) Mat16_m3go
{
    float m[16];
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixScaling(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationZ(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern D3DXMATRIX *g_89b564;

struct Sprite_m3go;

struct Part_m3go
{
    short frame0;
    short pad2;
    short base;
    short speed;
    Sprite_m3go *sprite;
    Part_m3go *parent;
    float pivot_x;
    float pivot_y;
    float x;
    float y;
    float scale_x;
    float scale_y;
    float angle;
    float alpha;
    char pad30[0x18];
    unsigned char flags;
    char pad49[3];
};

struct Sprite_m3go
{
    short w;
    short h;
    char pad4[0x18];
    int count;
    Part_m3go *parts;
};

extern float g_9564e0;
extern float g_9564e4;
extern float g_9564e8;
extern int g_986b28;

void FUN_429150();
void FUN_4291d0();
void FUN_48bc00(Part_m3go *, float);
int FUN_48bcb0(Part_m3go *, float);
int FUN_48bcf0(Sprite_m3go *, float);

struct Rect_m3go
{
    float f0;
    float u0;
    float v0;
    float u1;
    float v1;
};

struct Image_m3go
{
    int w;
    int h;
    int f8;
    int count;
    Rect_m3go *rect;
    int tex;
};

struct Cmd_m3go
{
    int f0;
    unsigned int colour;
    unsigned int flags;
    int tex;
    int one;
    D3DXMATRIX mat;
    float verts[12];
    float uv[8];
    float sx;
    float sy;
    int three0;
    int three1;
    int zero;
};

struct CmdEx_m3go
{
    Cmd_m3go c;
    Cmd_m3go *link;
};

extern unsigned int g_7551b4;
extern int g_9564f4;
extern int g_9564f8;
extern int g_986b2c;
extern int g_986b30;
extern Cmd_m3go g_986b34[48];

void FUN_48bba0(Image_m3go *, float);
int FUN_42a030(int id);
void FUN_42ddf0(int tex, float *size);
void FUN_42d0c0(CmdEx_m3go *, float);

// NONMATCHING: x87 values iw/ih stay in registers in our build; the EXE spills them to the stack and reloads (frame and store order follow)
void FUN_428bd0(Part_m3go *p, float frame, float alpha, int colour, Image_m3go *s)
{
    if (!p || !s)
        return;
    float t[3];
    D3DXMATRIX m = *g_89b564;
    FUN_48bba0(s, frame);
    int tex = s->tex;
    if (tex == -1 || s->count <= 0)
        return;
    CmdEx_m3go ex;
    ex.c.three0 = 3;
    ex.c.three1 = 3;
    ex.c.one = 1;
    ex.c.mat = m;
    ex.c.colour = ((int)(alpha * 255.0f) << 24) | (g_7551b4 & 0xffffff);
    ex.c.tex = FUN_42a030(tex);
    if (!ex.c.tex)
        return;
    FUN_42ddf0(tex, &t[1]);
    t[0] = 1.0f / t[1];
    Rect_m3go *r = s->rect;
    unsigned char fl = p->flags;
    ex.c.sx = g_9564e4;
    ex.c.verts[0] = 0.0f;
    ex.c.verts[1] = 0.0f;
    ex.c.verts[2] = 0.0f;
    ex.c.verts[3] = 0.0f;
    ex.c.verts[5] = 0.0f;
    ex.c.verts[7] = 0.0f;
    ex.c.verts[8] = 0.0f;
    ex.c.verts[11] = 0.0f;
    ex.c.zero = 0;
    ex.c.uv[0] = t[0] * r->u1;
    t[1] = 1.0f / t[2];
    ex.c.uv[1] = 1.0f - t[1] * r->v0;
    ex.c.uv[2] = t[0] * r->u1;
    ex.c.uv[3] = 1.0f - t[1] * r->v1;
    ex.c.uv[4] = t[0] * r->u0;
    ex.c.uv[5] = 1.0f - t[1] * r->v1;
    ex.c.uv[6] = t[0] * r->u0;
    ex.c.uv[7] = 1.0f - t[1] * r->v0;
    ex.c.sy = g_9564e8;
    ex.c.flags = ((unsigned char)~fl & 4) | 0x41;
    ex.c.verts[4] = (float)s->h;
    ex.c.verts[6] = (float)s->w;
    ex.c.verts[9] = (float)s->w;
    ex.c.verts[10] = (float)s->h;
    if (g_9564f4)
        ex.c.flags |= 0x100000;
    else if (g_9564f8)
        ex.c.flags |= 0x200000;
    if (fl & 8)
    {
        if (!g_986b28)
        {
            g_986b28 = 1;
            g_986b34[g_986b30] = ex.c;
            g_986b2c = *(int *)&alpha;
            return;
        }
    }
    else if (!g_986b28)
    {
        FUN_42d0c0(&ex, (float)colour);
        return;
    }
    ex.c.flags |= 0xc0000;
    ex.link = &g_986b34[g_986b30];
    FUN_42d0c0(&ex, (float)colour);
    g_986b28 = 0;
    if (++g_986b30 >= 0x30)
        g_986b30 = 0;
}

// NONMATCHING: the angle spill is scheduled before the Translation pushes; the EXE stores it between them
void FUN_429220(Part_m3go *p, float t)
{
    if (!p)
        return;
    FUN_429220(p->parent, t);
    FUN_48bc00(p, t);
    Mat16_m3go m;
    float angle = p->angle * 0.017453292f;
    D3DXMatrixTranslation((D3DXMATRIX *)&m, p->x, p->y, 0.0f);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixRotationZ((D3DXMATRIX *)&m, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixScaling((D3DXMATRIX *)&m, p->scale_x * 0.01f, p->scale_y * 0.01f, 1.0f);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixTranslation((D3DXMATRIX *)&m, -p->pivot_x, -p->pivot_y, 0.0f);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    g_9564e0 += angle;
    g_9564e4 = g_9564e4 * p->scale_x * 0.01f;
    g_9564e8 = g_9564e8 * p->scale_y * 0.01f;
}

void FUN_429350(Part_m3go *p, float t, float alpha, int colour)
{
    if (!p || !p->sprite)
        return;
    FUN_429150();
    FUN_429220(p, t);
    if (FUN_48bcb0(p, t) || g_986b28)
    {
        float frame = (t - p->frame0) * (p->speed * 0.00024414062f) + p->base;
        float a = p->alpha * 0.01f;
        a *= alpha;
        if (p->flags & 1)
            FUN_428bd0(p, frame, a, colour, (Image_m3go *)p->sprite);
        else
        {
            Sprite_m3go *s = p->sprite;
            if (FUN_48bcf0(s, frame))
            {
                for (int i = s->count - 1; i >= 0; i--)
                    FUN_429350(&s->parts[i], frame, a, colour);
            }
        }
    }
    FUN_4291d0();
}

KEEP_FUNCTION(FUN_429350)

struct Info_m3go
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};

struct Draw_m3go
{
    Info_m3go info;
    float sx;
    float sy;
    char pad1c[8];
    float x;
    float y;
    int extra;
    int pad30;
    int flags;
    char pad38[0x10];
};

struct GroupEntry_m3go
{
    int id;
    unsigned short x;
    unsigned short y;
    short pad8;
    unsigned short bits;
    int padc;
};

struct Group_m3go
{
    unsigned int count;
    GroupEntry_m3go *entries;
};

struct GroupSet_m3go
{
    char pad0[0x10];
    unsigned int count;
    Group_m3go *groups;
};

struct Bank_m3go
{
    GroupSet_m3go *set;
    char pad4[0x28];
};

extern Bank_m3go g_956d8c[0x4b];

void FUN_42c2f0(Info_m3go *out, int handle);
void FUN_42cfe0(Draw_m3go *d, float scale);

// NONMATCHING: group pointer, count spill slot and the bits word load are scheduled differently
void FUN_42d5f0(int id, int x, int y, float scale, int extra, int flags)
{
    unsigned int hi = (id >> 16) & 0xffff;
    unsigned int lo = id & 0xffff;
    if (hi >= 0x4b)
        return;
    GroupSet_m3go *set = g_956d8c[hi].set;
    if (!set || set->count <= lo)
        return;
    Group_m3go *g = &set->groups[lo];
    unsigned int n = g->count;
    GroupEntry_m3go *e = g->entries;
    Draw_m3go d;
    memset(&d, 0, sizeof(d));
    d.sx = 1.0f;
    d.sy = 1.0f;
    d.extra = -1;
    for (unsigned int i = 0; i < n; i++, e++)
    {
        FUN_42c2f0(&d.info, e->id | (hi << 16));
        d.x = (float)(e->x + x);
        d.y = (float)(e->y + y);
        d.extra = extra;
        d.flags = flags;
        if (e->bits & 1)
            d.flags |= 1;
        if (e->bits & 2)
            d.flags |= 2;
        FUN_42cfe0(&d, scale);
    }
}

KEEP_FUNCTION(FUN_42d5f0)

struct SoundCmd_m3go
{
    int type;
    int channel;
    int value;
};

extern int g_98abd0;
extern float g_98abd4;
extern int g_95b208;
extern int g_95b20c;
extern int g_955c78;
extern int g_956140;
extern int g_955b18;
extern int g_955b10;
extern float g_956104;
extern SoundCmd_m3go g_955ca0[88];

void FUN_424c80();
float FUN_449360(float x);

// NONMATCHING: the queue wrap stores the zero from ebp (known zero) where the EXE stores the reset head from esi
void FUN_424f80()
{
    int vol = 0;
    int pitch = 0;
    FUN_424c80();
    if (++g_98abd0 & 1)
        return;
    g_98abd4 += 0.034906585f;
    if (g_95b208)
    {
        pitch = (int)(FUN_449360(g_98abd4 + 3.141592f) * 8.0f + g_95b208);
        if (pitch < 0)
            pitch = 0;
        else if (pitch > 127)
            pitch = 127;
    }
    if (g_95b20c)
    {
        vol = (int)(FUN_449360(g_98abd4) * 10.0f + g_95b20c);
        if (vol < 0)
            vol = 0;
        else if (vol > 127)
            vol = 127;
    }
    int head = g_955c78;
    int tail = g_956140;
    if (head == tail)
        return;
    if (g_955b18 != pitch)
    {
        g_955ca0[head].type = 2;
        g_955ca0[head].channel = 2;
        g_955b18 = pitch;
        g_955ca0[head].value = pitch;
        g_955c78 = ++head;
        if (head == 88)
        {
            head = 0;
            g_955c78 = head;
        }
    }
    if (head == tail)
        return;
    int f = (int)(vol * g_956104);
    int v = f < 0 ? 0 : (f > 127 ? 127 : f);
    if (g_955b10 == v)
        return;
    g_955ca0[head].type = 2;
    g_955ca0[head].channel = 0;
    g_955b10 = v;
    g_955ca0[head].value = v;
    g_955c78 = ++head;
    if (head == 88)
        g_955c78 = 0;
}

KEEP_FUNCTION(FUN_424f80)

struct Music_m3go
{
    int track;
    float vol;
    int f8[5];
};

extern Music_m3go g_9560f0;
extern Music_m3go g_624258[];
extern int g_955ae8;
extern int g_955b00;
extern int g_955ae0;
extern int g_955af8;

char FUN_48b1c0();

// NONMATCHING: queue wrap stores the known zero from edi (EXE: the reset head in esi), and one x87 multiply has swapped operands
void FUN_427b10(char c, int t, int on)
{
    char k = FUN_48b1c0();
    int tail = g_956140;
    g_9560f0 = g_624258[k];
    int head = g_955c78;
    int f;
    if (on)
    {
        if (head == tail)
            return;
        if (g_955ae8 != 0x73)
        {
            g_955ca0[head].type = 0;
            g_955ca0[head].channel = 2;
            g_955ae8 = 0x73;
            g_955ca0[head].value = 0x73;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
        if (g_955b00 != 0x73)
        {
            g_955ca0[head].type = 1;
            g_955ca0[head].channel = 2;
            g_955b00 = 0x73;
            g_955ca0[head].value = 0x73;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
        f = (int)(g_9560f0.vol * 19.0f);
        int v = f < 0 ? 0 : (f > 127 ? 127 : f);
        if (g_955ae0 != v)
        {
            g_955ca0[head].type = 0;
            g_955ca0[head].channel = 0;
            g_955ae0 = v;
            g_955ca0[head].value = v;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
        f = (int)(g_9560f0.vol * 0.0f);
    }
    else
    {
        if (head == tail)
            return;
        if (g_955ae8 != 0)
        {
            g_955ca0[head].type = 0;
            g_955ca0[head].channel = 2;
            g_955ae8 = 0;
            g_955ca0[head].value = 0;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
        if (g_955b00 != 0)
        {
            g_955ca0[head].type = 1;
            g_955ca0[head].channel = 2;
            g_955b00 = 0;
            g_955ca0[head].value = 0;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
        f = (int)(g_9560f0.vol * 0.0f);
        int v = f < 0 ? 0 : (f > 127 ? 127 : f);
        if (g_955ae0 != v)
        {
            g_955ca0[head].type = 0;
            g_955ca0[head].channel = 0;
            g_955ae0 = v;
            g_955ca0[head].value = v;
            g_955c78 = ++head;
            if (head == 88)
            {
                head = 0;
                g_955c78 = head;
            }
        }
        if (head == tail)
            return;
    }
    int v = f < 0 ? 0 : (f > 127 ? 127 : f);
    if (g_955af8 == v)
        return;
    g_955ca0[head].type = 1;
    g_955ca0[head].channel = 0;
    g_955af8 = v;
    g_955ca0[head].value = v;
    g_955c78 = ++head;
    if (head == 88)
        g_955c78 = 0;
}

KEEP_FUNCTION(FUN_427b10)

struct Vec3_m3go
{
    float x, y, z;
};

struct Racer_m3go
{
    char pad0[4];
    unsigned char state;
    char pad5[0xf];
    Vec3_m3go pos;
    Vec3_m3go fwd;
    char pad2c[0x260 - 0x2c];
    unsigned short lap;
    char pad262[0x2f0 - 0x262];
    unsigned char flags2f0;
    char pad2f1[0x31c - 0x2f1];
    int voice;
    char pad320[0xd14 - 0x320];
    int mode;
};

struct RacerSlot_m3go
{
    Racer_m3go *obj;
    char pad4[0x38];
};

struct Horn_m3go
{
    char pad0[0x230];
    int warned[32];
};

struct Obj_7f9460_m3go
{
    int FUN_55a930();
};

extern RacerSlot_m3go g_799b38_m3go[32];
extern unsigned char g_79fb50[32];
extern Obj_7f9460_m3go g_7f9460;
extern unsigned int g_624014[];

void __stdcall FUN_4393e8(Vec3_m3go *, const Vec3_m3go *);
void FUN_40eff0(Vec3_m3go *out, const Vec3_m3go *a, const Vec3_m3go *b);
void FUN_424940(unsigned int);

// NONMATCHING: register choice: the EXE keeps the slot index in ebx and reloads the own-car pointer from the stack; ours does the reverse
void FUN_426f50(Racer_m3go *me, Horn_m3go *h)
{
    int i = 1;
    int *warned = &h->warned[1];
    for (RacerSlot_m3go *s = &g_799b38_m3go[9]; s < &g_799b38_m3go[32]; s++, i++, warned++)
    {
        int st = g_79fb50[i] & 3;
        if (st == 1)
        {
            *warned = 0;
            continue;
        }
        if (st != 2)
            continue;
        Racer_m3go *c = s->obj;
        if (c->state & 0x41)
            continue;
        if (c->flags2f0 & 2)
            continue;
        if (g_7f9460.FUN_55a930())
        {
            int m = c->mode;
            if (m == 1 || m == 4 || m == 5 || m == 2 || m == 3)
                continue;
        }
        if (me->lap - c->lap < -2)
        {
            *warned = 0;
            continue;
        }
        if (*warned)
            continue;
        Vec3_m3go fwd;
        Vec3_m3go dir;
        Vec3_m3go side;
        dir.x = c->pos.x - me->pos.x;
        dir.y = c->pos.y - me->pos.y;
        fwd.x = me->fwd.x;
        dir.z = c->pos.z - me->pos.z;
        fwd.y = me->fwd.y;
        fwd.z = me->fwd.z;
        FUN_4393e8(&dir, &dir);
        FUN_4393e8(&fwd, &fwd);
        if (dir.z * fwd.z + dir.x * fwd.x + dir.y * fwd.y > 0.0f)
            continue;
        FUN_40eff0(&side, &dir, &fwd);
        FUN_424940(g_624014[(side.y > 0.0f ? 1 : 0) + c->voice * 2]);
        h->warned[i] = 1;
        return;
    }
}

