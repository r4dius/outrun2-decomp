#include "matching.h"
extern const float g_62818c;
extern const float g_5a29ec;

struct Msg_454260
{
    int type;
    int value;

    void FUN_48f8e0();
};

struct Pad_454260
{
    int FUN_56ee70();
};

struct Obj_454260
{
    char FUN_4920c0();
    void FUN_431380();
    void FUN_4355f0();
    void FUN_48f900();
    void FUN_491cc0();
};

struct Game_454260
{
    char pad0[0x218];
    int mode;

    int FUN_4412c0();
    void FUN_444780(int id);
};

struct Net_454260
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
    virtual Msg_454260 *v9();
    char f4;
    char busy;

    char FUN_454260();
};

extern Pad_454260 g_659930_p;
extern Obj_454260 g_830d48_o;
extern Obj_454260 g_988ed4_o;
extern Obj_454260 g_98a628_o;
extern Obj_454260 g_988e78_o;
extern Obj_454260 g_988eb4_o;
extern Net_454260 g_98a650_n;
extern Net_454260 g_988dc8_n;
extern char g_98a648;
extern int g_7d68cc;
extern char g_7d68cb;
extern char g_7d68d0;
extern char g_7d68d2;
extern char g_7d68d3;
extern char g_659951;
Game_454260 *FUN_4035f0_n();
void FUN_49e4d0(int v);

// NONMATCHING: block layout (early returns and the shared menu-reset tail) differs
char Net_454260::FUN_454260()
{
    if (!(g_659930_p.FUN_56ee70() & 3))
        return 0;
    if ((g_659930_p.FUN_56ee70() & 4))
        return 0;
    Msg_454260 *m = v9();
    if (!m)
        return 1;
    switch (m->type)
    {
    case 0:
    case 1:
        return 0;
    case 4:
        g_7d68cc = m->value;
        FUN_49e4d0(0x46);
        m->FUN_48f8e0();
        return 0;
    case 2:
        g_7d68d3 = g_830d48_o.FUN_4920c0();
        g_7d68cc = m->value;
        m->FUN_48f8e0();
        break;
    case 6:
        if (g_659930_p.FUN_56ee70() == 2 && FUN_4035f0_n()->mode == 2)
        {
            g_7d68cc = m->value;
            break;
        }
        g_7d68cb = 0;
        m->FUN_48f8e0();
        return 0;
    case 7:
        if (g_659930_p.FUN_56ee70() == 2 && FUN_4035f0_n()->mode == 2 && !g_7d68d2)
        {
            g_7d68cc = m->value;
            if (this == &g_98a650_n && g_98a648)
            {
                if (busy)
                    v5();
                else
                {
                    m->FUN_48f8e0();
                reset_menus:
                    g_988ed4_o.FUN_431380();
                    g_98a628_o.FUN_4355f0();
                }
            }
            else if (busy)
                v5();
            else
            {
                m->FUN_48f8e0();
                if (this == &g_98a650_n)
                    goto reset_menus;
                if (this == &g_988dc8_n)
                {
                    g_988e78_o.FUN_48f900();
                    g_988eb4_o.FUN_491cc0();
                }
            }
            break;
        }
        g_7d68cb = 0;
        if (!g_7d68d2 && FUN_4035f0_n()->FUN_4412c0() != 0x3d)
            FUN_4035f0_n()->FUN_444780(0x3d);
        m->FUN_48f8e0();
        return 0;
    case 3:
        g_7d68cc = m->value;
        g_659951 = 1;
        FUN_49e4d0(0x46);
        return 0;
    case 5:
        g_7d68cc = m->value;
        g_659951 = 1;
        FUN_49e4d0(0x49);
        return 0;
    default:
        return 0;
    }
    if (!g_7d68d0)
        g_7d68cb = 1;
    return 0;
}

KEEP_METHOD(char, Net_454260, FUN_454260, ())

struct Anim_481a40
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
};

struct Node_481a40
{
    Anim_481a40 *anim;
    Node_481a40 *next;
};

struct List_481a40
{
    char pad0[0xc];
    Node_481a40 *head;
    int f10;
    Node_481a40 *cur;

    Anim_481a40 *First()
    {
        cur = head;
        if (!cur)
            return 0;
        return cur->anim;
    }

    Anim_481a40 *Next()
    {
        if (!cur)
            return 0;
        cur = cur->next;
        if (!cur)
            return 0;
        return cur->anim;
    }
};

struct Rank_481a40
{
    int value;
    char pad4[0x74 - 4];
};

extern int g_78026c;
extern char g_5b4a28[];
void FUN_4bb9e0(int idx, int value);
void FUN_4bc990(int, int, int, const char *);
void FUN_429530(int id, float x, float y, int layer, int value);
int sprintf(char *, const char *, ...);

struct Screen_481a40
{
    char pad0[0x74];
    int mode;
    List_481a40 *anims;
    char pad7c[0x100 - 0x7c];
    int order[5];
    char pad114[0x154 - 0x114];
    int f154;
    char pad158[0x16c - 0x158];
    int count;
    char pad170[0x3a24 - 0x170];
    Rank_481a40 ranks[0x40];
    char pad_r[0x5800 - 0x3a24 - 0x40 * 0x74];
    int frames;
    char pad5804[0x7604 - 0x5804];
    int f7604;
    char pad7608[0x7628 - 0x7608];
    int f7628;

    void FUN_4fdc10();
    void FUN_4fdf90();
    void FUN_4fe440();
    void FUN_4fc800();
    void FUN_4fe0d0();
    void FUN_4fe360();
    void FUN_481a40();
};

void Screen_481a40::FUN_481a40()
{
    char text[12];
    if (f7604 || f7628)
    {
        FUN_4fe0d0();
        FUN_4fe360();
    }
    else if (g_78026c != 0x14)
    {
        if (anims)
        {
            for (Anim_481a40 *a = anims->First(); a; a = anims->Next())
                a->v5();
        }
        for (int i = 0; i <= count; i++)
        {
            if (i < 5)
                FUN_4bb9e0(i, ranks[order[i]].value);
        }
        int t = frames;
        int n = t / 37;
        if (n > 99)
            n = 99;
        switch (mode)
        {
        case 0:
            FUN_429530(0x460064, 0, 0, 0, n);
            break;
        case 1:
            FUN_429530(0x2c006d, 0, 0, 0, n);
            break;
        case 2:
            FUN_429530(0x460063, 0, 0, 0, n);
            break;
        }
        sprintf(text, g_5b4a28, t);
        FUN_4bc990(10, 0x206, 0x1b2, text);
        FUN_4fdc10();
        FUN_4fdf90();
        if (f154)
        {
            FUN_4fe440();
            FUN_4fc800();
            return;
        }
    }
    FUN_4fc800();
}

KEEP_METHOD(void, Screen_481a40, FUN_481a40, ())

struct Anim_482140
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Node_482140
{
    Anim_482140 *anim;
    Node_482140 *next;
};

struct List_482140
{
    char pad0[0xc];
    Node_482140 *head;
    int f10;
    Node_482140 *cur;

    Anim_482140 *First()
    {
        cur = head;
        if (!cur)
            return 0;
        return cur->anim;
    }

    Anim_482140 *Next()
    {
        if (!cur)
            return 0;
        cur = cur->next;
        if (!cur)
            return 0;
        return cur->anim;
    }
};

struct Target_482140
{
    char pad0[8];
    int type;
};

struct Car_482140
{
    char pad0[0x5c];
    int ghost;
};

struct Screen_482140
{
    char pad0[0x78];
    List_482140 *anims;
    char pad7c[4];
    Target_482140 *target;
    char pad84[0x154 - 0x84];
    int f154;
    int f158;
    int f15c;
    char pad160[0x17c - 0x160];
    float prev_time;
    float time;
    float delta;
    int f188;
    float angle;
    float f190;
    char pad194[0x762c - 0x194];
    int f762c;
    char pad7630[0x7660 - 0x7630];
    Car_482140 *car;
    int f7664;

    void FUN_500150();
    void FUN_4faeb0();
    void FUN_4fc490();
    void FUN_482010();
    int FUN_4fb390(Target_482140 *t);
    void FUN_4ffec0(Target_482140 *t);
    void FUN_4ff5a0();
    void FUN_4fee30();
    void FUN_4fe3c0();
    void FUN_4fd1d0();
    void FUN_4fd720();
    void FUN_4fdf60();
    void FUN_4fea00();
    void FUN_4fe310();
    void FUN_4fc7b0();
    void FUN_482140();
};

double FUN_4af500();
float FUN_449470(float a);
float FUN_449360(float x);
void __stdcall FUN_505850(Target_482140 *t);
void FUN_45bcd0();
extern float g_62812c;
extern unsigned char g_79fb50;
extern Car_482140 *g_799d18_c;

void Screen_482140::FUN_482140()
{
    if (f154 && !f158)
    {
        FUN_500150();
        f762c = 0;
    }
    prev_time = time;
    time = FUN_4af500() * g_62812c;
    delta = time - prev_time;
    car = 0;
    if ((g_79fb50 & 3) == 2)
        car = g_799d18_c;
    FUN_4faeb0();
    FUN_4fc490();
    if (g_78026c == 0x10 || g_78026c == 0x12)
    {
        angle += 0.209439516f;
        angle = FUN_449470(angle);
        f190 = FUN_449360(angle);
        FUN_482010();
        if (target)
        {
            FUN_505850(target);
            if (!f188)
            {
                f7664 = FUN_4fb390(target);
                if (f7664 && target->type == 4)
                    FUN_4ffec0(target);
            }
        }
        else if (!f188)
            f7664 = FUN_4fb390(0);
        if (anims && !car->ghost)
        {
            for (Anim_482140 *a = anims->First(); a; a = anims->Next())
                a->v3();
        }
    }
    FUN_4ff5a0();
    if (g_78026c == 0x10)
        FUN_4fee30();
    if (f154 && f15c != -1)
        FUN_4fe3c0();
    FUN_4fd1d0();
    if (g_78026c == 0x10)
    {
        FUN_4fd720();
        FUN_4fdf60();
    }
    FUN_4fea00();
    FUN_4fe310();
    FUN_4fc7b0();
    FUN_45bcd0();
}

KEEP_METHOD(void, Screen_482140, FUN_482140, ())

struct Spot_47b890
{
    int block;
    int kind;
    unsigned short line;
    signed char side;
    char padb;
    int fc;
};

struct Car_47b890
{
    char pad0[4];
    unsigned char flags;
    char pad5[0x5c - 5];
    Spot_47b890 spot;
    char pad6c[0x268 - 0x6c];
    float speed;
    char pad26c[0xb08 - 0x26c];
    float lane_pos;
    char padb0c[0xc32 - 0xb0c];
    signed char gear;
    unsigned char gear_flags;
};

float FUN_479d90(Spot_47b890 *spot, int course, signed char side);
unsigned char FUN_46f7a0(Car_47b890 *car);
int FUN_44dc50(int);
int FUN_44f0f0(int type, unsigned short code);

void FUN_47b890(Car_47b890 *car)
{
    if (car->flags & 1)
    {
        if (car->spot.block == 1)
        {
            car->gear = (signed char)(int)(car->speed * 0.25f);
            if (car->spot.kind == 0x65)
                car->gear = car->gear + 3;
        }
        else
        {
            Spot_47b890 spot = car->spot;
            spot.side = 2;
            float r = FUN_479d90(&spot, 0, 3);
            float d;
            if (r < 1.0f)
                d = 1.0f;
            else
            {
                d = r;
                if (d > 4.0f)
                    d = 4.0f;
            }
            signed char g = (signed char)(int)(car->speed / d);
            car->gear = g;
            int f = car->gear_flags = FUN_46f7a0(car);
            if (f & 0x20)
                car->gear = ++g;
            if (f & 0x10)
                car->gear = car->gear + 1;
        }
    }
    else
        car->gear = (signed char)(int)(car->lane_pos * 0.25f + (float)car->spot.side + 0.5f);
    if (car->gear < 0)
        car->gear = 0;
    else if (car->gear > 5)
        car->gear = 5;
    signed char lo;
    signed char hi;
    if (car->spot.block)
    {
        if (car->spot.kind == 0x64)
        {
            lo = 0;
            hi = 2;
        }
        else
        {
            lo = 3;
            hi = 5;
        }
    }
    else if (!FUN_44f0f0(FUN_44dc50(car->spot.fc), car->spot.line))
    {
        lo = 0;
        hi = 5;
    }
    else if (car->spot.side < 3)
    {
        lo = 0;
        hi = 2;
    }
    else
    {
        lo = 3;
        hi = 5;
    }
    if (car->gear < lo)
        car->gear = lo;
    else if (car->gear > hi)
        car->gear = hi;
}

KEEP_FUNCTION(FUN_47b890)

struct Packed_479d90
{
    short x;
    short y;
    short z : 15;
    unsigned short flag : 1;
};

struct Vec3_479d90
{
    float x, y, z;
};

struct Point_479d90
{
    float x, y, z, w;
    int f10;
};

struct Seg_804480_d
{
    short tag;
    short pad;
    Packed_479d90 points[(0x1030 - 4) / 6];
};

struct Seg_80a670_d
{
    short tag;
    short pad;
    Packed_479d90 points[(0x70c - 4) / 6];
};

extern Seg_804480_d g_804480_d[][6];
extern Seg_80a670_d g_80a670_d[][12];
extern const float g_59943c;
void FUN_46ffc0(Packed_479d90 *p, Point_479d90 *out);
int FUN_44bed0(int);
void FUN_409f90(int);
void FUN_40a170(int);
void FUN_40a7d0(Point_479d90 *, const Point_479d90 *);
void FUN_40a010();
void FUN_40efa0(Vec3_479d90 *, const Point_479d90 *, const Point_479d90 *);
float FUN_40f0e0(Vec3_479d90 *);

inline short *Segment_479d90(int block, int course, int side)
{
    if (!block)
        return &g_804480_d[course][side].tag;
    return &g_80a670_d[course][side].tag;
}

inline void Decode_479d90(Packed_479d90 *p, Point_479d90 *out)
{
    out->x = p->x * g_62818c * g_5a29ec;
    out->y = p->z * g_62818c * g_5a29ec;
    out->z = p->y * g_62818c * g_5a29ec;
    out->f10 = 0;
    out->w = p->flag ? (-3.691162f) : 1.3840332f;
}

// NONMATCHING: the EXE keeps FLT_EPSILON in xmm3 across the FUN_46ffc0 call
float FUN_479d90(Spot_47b890 *spot, int course, signed char side)
{
    Vec3_479d90 d;
    Point_479d90 a;
    Point_479d90 b;
    int block = spot->block;
    Decode_479d90((Packed_479d90 *)(Segment_479d90(block, course, spot->side) + 2) + (short)spot->line, &a);
    if (1.1920929e-07f >= a.w)
        return g_59943c;
    Spot_47b890 s = *spot;
    short *seg = Segment_479d90(s.block, course, side);
    if (*seg != 0x4f53)
        return g_59943c;
    FUN_46ffc0((Packed_479d90 *)(seg + 2) + (short)s.line, &b);
    if (1.1920929e-07f >= b.w)
        return g_59943c;
    FUN_409f90(FUN_44bed0(block));
    FUN_40a7d0(&a, &a);
    if (spot->block != s.block)
        FUN_40a170(FUN_44bed0(s.block));
    FUN_40a7d0(&b, &b);
    FUN_40a010();
    FUN_40efa0(&d, &a, &b);
    return FUN_40f0e0(&d);
}

KEEP_FUNCTION(FUN_479d90)
