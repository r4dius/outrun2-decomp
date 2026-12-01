#include "matching.h"
#include <string.h>

struct Popup_8444c8
{
    int index;
    int type;
    int amount;
    int timer;
    int y;
    float alpha;
    int style;
    int rank;
    int lane;
};

struct Car_4b9770
{
    char pad0[0x11];
    signed char rank;
    unsigned char lane;
    char pad13[0xb72 - 0x13];
    short boost;
    char padb74[0xc5c - 0xb74];
    int flags;
};

extern int g_8447dc[];
extern Popup_8444c8 g_8444c8[10];

inline int FindPopup_4b9770()
{
    int i;
    for (i = 0; i < 10; i++)
    {
        if (g_8444c8[i].timer <= 0)
            return i;
    }
    return -1;
}

void FUN_4b9770(int *player, Car_4b9770 *car, int amount, int type)
{
    g_8447dc[*player] += amount;
    int count = 0;
    int old = 0;
    if (type <= 0)
        return;
    if (type > 4 && type != 6)
        return;
    int slot = FindPopup_4b9770();
    if (slot < 0)
        return;
    for (int i = 0; i < 10; i++)
    {
        if (g_8444c8[i].timer > 0)
        {
            count++;
            if (g_8444c8[i].timer >= 140)
                old++;
        }
    }
    old += 140;
    g_8444c8[slot].index = count++;
    g_8444c8[slot].type = type;
    g_8444c8[slot].amount = amount;
    g_8444c8[slot].timer = old;
    g_8444c8[slot].y = count * 26;
    g_8444c8[slot].alpha = 0.0f;
    g_8444c8[slot].style = 1;
    if (!(car && (type == 1 || type == 2 || type == 3)))
    {
        g_8444c8[slot].rank = 0;
        g_8444c8[slot].lane = 0;
    }
    else
    {
        g_8444c8[slot].rank = car->rank;
        g_8444c8[slot].lane = car->lane > 2 ? 0 : car->lane;
        if (car->flags & 0x400000)
            g_8444c8[slot].style = type == 3 ? 15 : 13;
        else if (car->boost > 0)
            g_8444c8[slot].style = type == 3 ? 14 : 12;
        else
            g_8444c8[slot].style = type == 3 ? 17 : 1;
    }
}

KEEP_FUNCTION(FUN_4b9770)

struct Pt_4ae750
{
    float x;
    float y;
};

struct Node_5c4748
{
    int a;
    int b;
    int left;
    int right;
};

struct Map_842048
{
    Pt_4ae750 pos;
    Pt_4ae750 pts[12];
    int state[12];
    int e0;
    int e4;
    int e8;
    int handle;
    int text;
    int f4;
    int f8;
    int fc;
};

struct Mat_4ae750
{
    float m[16];
};

extern Map_842048 g_842048;
extern Node_5c4748 g_5c4748[];
extern Pt_4ae750 g_5c4830[];
extern int g_5c4b80[];
extern int g_5c48b0[];
extern int g_78024c;
char FUN_48b140();
char FUN_48b160();
int FUN_451350(int);
int FUN_428320(int, int, int);
int FUN_428440(int, int, int, int);
Mat_4ae750 *__stdcall FUN_4393a6(Mat_4ae750 *, float, float, float);
void FUN_4287b0(int, Mat_4ae750 *);

void FUN_4ae750()
{
    Mat_4ae750 m;
    int text;
    int i = 0;
    int node = 0;
    char player = FUN_48b140();
    if (player >= 0 && FUN_48b160())
        text = g_5c48b0[g_5c4b80[player] * 30 + player];
    else
        text = 0x340017;
    g_842048.fc = 0;
    for (int k = 0; k < 12; k++)
    {
        g_842048.pts[k].x = -10000.0f;
        g_842048.pts[k].y = -10000.0f;
        g_842048.state[k] = 0;
    }
    g_842048.pos = g_5c4830[1];
    g_842048.pts[0] = g_5c4830[1];
    g_842048.e0 = 0;
    g_842048.e4 = 0;
    g_842048.e8 = 40;
    g_842048.pts[1] = g_5c4830[3];
    g_842048.f4 = -1;
    for (; i < 4; i++)
    {
        int r = FUN_451350(i);
        if (r == 1)
        {
            node = g_5c4748[node].right;
            g_842048.state[i * 2 + 1] = 2;
        }
        else if (r == 0)
        {
            node = g_5c4748[node].left;
            g_842048.state[i * 2 + 1] = 1;
        }
        else
        {
            g_842048.state[i * 2 + 1] = -1;
            break;
        }
        g_842048.pts[i * 2 + 2] = g_5c4830[g_5c4748[node].a];
        g_842048.pts[i * 2 + 3] = g_5c4830[g_5c4748[node].b];
    }
    g_842048.text = text;
    if (g_78024c != 0 && g_78024c != 2)
    {
        FUN_428320(0x34000d, 1, 0);
        FUN_428320(0x340019, 5, 0);
    }
    else
    {
        FUN_428320(0x34000e, 1, 0);
        FUN_428320(0x34001a, 5, 0);
    }
    FUN_428320(0x34001d, 6, 1);
    g_842048.handle = FUN_428440(text, 4, 0x5b, 0x96);
    FUN_4393a6(&m, g_842048.pos.x, g_842048.pos.y, 0.0f);
    FUN_4287b0(g_842048.handle, &m);
}

struct Global_7f9460
{
    int FUN_55a930();
};

extern Global_7f9460 g_7f9460;
extern int g_780258;
extern int g_67f614;
extern int g_80fb14;
extern int g_680ad4;
extern int g_680ad8;
extern short g_8367bc;
extern short g_8367b0;
extern int g_8367c0[11];
extern int g_836718;
extern int g_83679c;
extern int g_8369ac;
extern int g_8369b0;
extern int g_836798;
extern int g_8367a8;
extern unsigned short g_8367f0;
void FUN_44b7a0();
void FUN_440d90();
void FUN_440110(int, int);
char FUN_43f860();
void FUN_4ef420();
void FUN_5051c0(int);
void FUN_46c2b0(int);
void FUN_46c2d0(int);
void FUN_451970();
void FUN_49fa60();
void FUN_4ad190();
void FUN_4acfb0();
void FUN_44c0b0();
void FUN_49a650();
int FUN_4efb50(int);
void FUN_43f900(int);
unsigned char FUN_456d60();
void FUN_44c020();
void FUN_42dfb0(int);
void FUN_44c080();

void FUN_49db20()
{
    int variant = g_780258;
    FUN_44b7a0();
    FUN_440d90();
    if (variant == 4 || variant == 6)
        FUN_440110(0x191, 0x20);
    else if (variant == 9)
        FUN_440110(0x192, 0x21);
    else if (variant == 7)
        FUN_440110(0x193, 0x22);
    else if (variant == 8)
        FUN_440110(0x194, 0x23);
    if (FUN_43f860())
    {
        g_67f614 = FUN_428440(0x480000, 3, 0x28, 0x3b);
        FUN_4ef420();
        if (g_780258 != 4)
            FUN_5051c0(1);
        FUN_46c2b0(g_780258 == 5);
        if (g_7f9460.FUN_55a930())
            FUN_46c2d0(-1);
    }
    else
    {
        FUN_5051c0(0);
    }
    if (g_80fb14 != 0)
    {
        g_680ad4 = 8;
        g_680ad8 = 16;
    }
    else if (g_780258 == 4)
    {
        g_680ad4 = 6;
        g_680ad8 = 18;
    }
    else
    {
        g_680ad4 = 4;
        g_680ad8 = 20;
    }
    FUN_451970();
    FUN_440d90();
    FUN_49fa60();
    FUN_440d90();
    FUN_4ad190();
    FUN_440d90();
    FUN_4acfb0();
    FUN_440d90();
    FUN_44c0b0();
    FUN_440d90();
    FUN_440d90();
    FUN_49a650();
    FUN_440d90();
    FUN_4efb50(0);
    FUN_440d90();
    if (g_780258 == 3 || g_780258 == 4)
        FUN_43f900(180);
    else
        FUN_43f900(120);
    g_8367bc = 360;
    g_8367b0 = 0;
    FUN_440d90();
    memset(g_8367c0, 0, sizeof(g_8367c0));
    g_836718 = 5;
    g_83679c = 0;
    g_8369ac = 0;
    g_8369b0 = 0;
    g_836798 = 0;
    g_8367a8 = 0;
    FUN_440110(1, 0x1c);
    g_8367f0 = FUN_456d60();
    FUN_440d90();
    FUN_44c020();
    FUN_42dfb0(0x15);
    if (g_780258 == 1 || g_780258 == 2 || g_780258 == 0)
        FUN_44c080();
}

struct Car_476040
{
    int pad0;
    unsigned char flags4;
    char pad5[0x1c4 - 5];
    float speed;
    char pad1c8[0x26c - 0x1c8];
    float grip;
    char pad270[0x324 - 0x270];
    int kind;
    char pad328[0xb58 - 0x328];
    int anim;
    int padb5c;
    short timer;
    short padb62;
    short timer2;
    short padb66;
    int padb68;
    char hit;
    unsigned char hits;
    char padb6e[0xc5c - 0xb6e];
    int flags;
    char padc60[0xd14 - 0xc60];
    int mode;
};

int FUN_46c3c0();
int FUN_46c3d0();
int FUN_45c440();
int FUN_44fe40();
void FUN_424940(int);
void FUN_4a2270(int, int, int, int, float);
void FUN_4a6ea0(int, int, int, int);

// NONMATCHING: the EXE compares kind in memory after the hit stores
void FUN_476040(Car_476040 *other, Car_476040 *car, int st)
{
    if (other->grip > 0.0f)
        car->anim = 11;
    else
        car->anim = 12;
    car->hit = 1;
    car->hits++;
    if (car->kind != 6)
    {
        if (!g_7f9460.FUN_55a930() || !FUN_46c3d0())
            car->speed = other->speed * 1.5f;
        car->timer = 120;
    }
    if (FUN_45c440() == 20)
        goto hit;
    if (g_7f9460.FUN_55a930() && FUN_46c3c0())
    {
        if (car->mode == 1)
        {
        hit:
            FUN_4a6ea0((int)car, 16, 0, 0);
            FUN_424940(0xce);
            if (FUN_44fe40() % 2 == 0)
                FUN_424940(0xcf);
            else
                FUN_424940(0xd0);
            return;
        }
        if (car->mode == 2)
            return;
        if (FUN_46c3d0())
        {
            st = 15;
            FUN_4a2270((int)car, st, 0, 0, 1.5f);
        }
        else
        {
            FUN_4a6ea0((int)car, st, 0, 0);
        }
        switch (st)
        {
        case 19:
            FUN_424940(0x65);
            return;
        case 16:
            FUN_424940(0x4f);
            return;
        case 18:
            FUN_424940(0x64);
            return;
        case 17:
            FUN_424940(0x5e);
            return;
        }
        return;
    }
    FUN_4a6ea0((int)car, st, 0, 0);
    switch (st)
    {
    case 19:
        FUN_424940(0x65);
        break;
    case 16:
        FUN_424940(0x4f);
        break;
    case 18:
        FUN_424940(0x64);
        break;
    case 17:
        FUN_424940(0x5e);
        break;
    }
    if ((car->flags4 & 0x20) && g_80fb14 != 0)
        return;
    if (FUN_45c440() == 14)
        return;
    car->timer2 = 120;
    if (g_780258 != 3 && g_780258 != 4)
        car->flags |= 1;
}

KEEP_FUNCTION(FUN_476040)

struct Vec3_48cc00
{
    float x, y, z;
};

struct Text_48cc00
{
    virtual void v0();
    void FUN_48e530(float, float);
    char pad[0x48c - 4];
};

struct Game_48cc00
{
    char pad[0xda0];
    float dt;
};

struct Box_48cc00
{
    char pad0[0x36];
    short w;
    short h;
    char pad3a[0x48 - 0x3a];
    Text_48cc00 text[4];
    char pad1278[0x1280 - 0x1278];
    Vec3_48cc00 pos;
    Vec3_48cc00 target;
    Vec3_48cc00 vel;
    char moving;

    void FUN_48cc00();
};

Game_48cc00 *FUN_4035f0_m2e();
void FUN_40f050(Vec3_48cc00 *, Vec3_48cc00 *, float);
void FUN_40ef10(Vec3_48cc00 *, Vec3_48cc00 *);

// NONMATCHING: the EXE keeps doneX on the stack until the final test
void Box_48cc00::FUN_48cc00()
{
    if (moving)
    {
        int doneX = vel.x == 0.0f;
        int doneY = vel.y == 0.0f;
        Vec3_48cc00 step;
        FUN_40f050(&step, &vel, FUN_4035f0_m2e()->dt);
        FUN_40ef10(&pos, &step);
        if ((vel.x < 0.0f && target.x >= pos.x) || (vel.x > 0.0f && pos.x >= target.x))
            doneX = 1;
        if ((vel.y < 0.0f && target.y >= pos.y) || (vel.y > 0.0f && pos.y >= target.y))
            doneY = 1;
        if (doneX && doneY)
        {
            pos = target;
            moving = 0;
        }
    }
    text[0].FUN_48e530(pos.x + 6.0f, pos.y + 5.0f);
    text[1].FUN_48e530(pos.x + 14.0f, pos.y + 38.0f);
    text[2].FUN_48e530(w + pos.x - 45.0f, h + pos.y - 38.0f);
    text[3].FUN_48e530(pos.x + 45.0f, h + pos.y - 38.0f);
}

KEEP_METHOD(void, Box_48cc00, FUN_48cc00, ())

struct Race_481250
{
    char pad0[0x78 - 0x0];
    int f78;
    int f7c;
    int f80;
    char pad84[0x88 - 0x84];
    int f88;
    int f8c;
    int f90;
    int f94;
    int f98;
    char pad9c[0xa0 - 0x9c];
    int fa0;
    int fa4;
    int fa8;
    char padac[0xec - 0xac];
    int fec;
    char padf0[0x13c - 0xf0];
    int f13c;
    int f140;
    int f144;
    int f148;
    int f14c;
    int f150;
    int f154;
    int f158;
    int f15c;
    int f160;
    int f164;
    int f168;
    char pad16c[0x17c - 0x16c];
    float f17c;
    float f180;
    float f184;
    int f188;
    float f18c;
    float f190;
    int f194;
    int f198;
    int f19c;
    int f1a0;
    char pad1a4[0x39fc - 0x1a4];
    int f39fc;
    int f3a00;
    int f3a04;
    int f3a08;
    float f3a0c;
    float f3a10;
    char pad3a14[0x5808 - 0x3a14];
    int f5808;
    int f580c;
    int f5810;
    char pad5814[0x7588 - 0x5814];
    char f7588;
    char pad7589[0x758c - 0x7589];
    int f758c;
    int f7590;
    char pad7594[0x759c - 0x7594];
    int f759c;
    char pad75a0[0x75ec - 0x75a0];
    int f75ec;
    char pad75f0[0x75f8 - 0x75f0];
    int f75f8;
    int f75fc;
    int f7600;
    int f7604;
    char pad7608[0x760c - 0x7608];
    float f760c;
    char pad7610[0x7614 - 0x7610];
    float f7614;
    int f7618;
    int f761c;
    float f7620;
    float f7624;
    int f7628;
    char pad762c[0x7644 - 0x762c];
    int f7644;
    int f7648;
    float f764c;
    int f7650;
    int f7654;
    int f7658;
    int f765c;
    int f7660;
    int f7664;
    int f7668;
    int f766c;
    float f7670;
    float f7674;
    int f7678;
    float f767c;
    float f7680;

    void FUN_481250(int);
};

double FUN_4af500();
extern float g_62812c;

void Race_481250::FUN_481250(int reset)
{
    if (reset)
    {
        f78 = 0;
        f7c = 0;
        f88 = 0;
        f90 = 0;
        f94 = 0;
        f98 = 1;
        fa0 = 0;
        fa4 = 0;
        fa8 = 1;
        f13c = 0;
        f140 = 0;
        f144 = 0;
        f168 = -1;
        f17c = 0.0f;
        f180 = 0.0f;
        f184 = 0.0f;
        f5810 = 0;
    }
    else
    {
        double v = FUN_4af500() * g_62812c;
        f184 = g_62812c;
        f17c = f180 = v;
    }
    f188 = 0;
    f7650 = 0;
    f7654 = 0;
    f7658 = 0;
    f765c = 0;
    f148 = 0;
    f14c = 0;
    f154 = 0;
    f158 = 0;
    f15c = 0;
    f150 = 0;
    f80 = 0;
    f8c = 0;
    f7660 = 0;
    f7668 = 0;
    f766c = 0;
    f7664 = 0;
    f7678 = 0;
    f194 = 0;
    f198 = 0;
    f7644 = 0;
    f39fc = 0;
    f3a00 = 0;
    f3a04 = 0;
    f5808 = 0;
    f580c = 0;
    f7588 = 0;
    f758c = 0;
    f7590 = 0;
    f759c = 0;
    f75ec = 0;
    f7628 = 0;
    f75f8 = 0;
    f75fc = 0;
    f7600 = 0;
    f7618 = 0;
    f761c = 0;
    f7604 = 0;
    f160 = 0;
    f164 = 0;
    f19c = 0;
    f1a0 = 0;
    fec = 0;
    f18c = 0.0f;
    f190 = 0.0f;
    f3a08 = 1;
    f3a0c = 0.0f;
    f3a10 = 0.0f;
    f7670 = 0.0f;
    f7674 = 0.0f;
    f767c = 0.0f;
    f7680 = 0.0f;
    f7648 = 410;
    f7614 = 1.0f;
    f7620 = 0.0f;
    f7624 = 0.0f;
    f760c = 0.0f;
    f764c = 1.0f;
}

KEEP_METHOD(void, Race_481250, FUN_481250, (int))

struct Reader_490290
{
    char *data;
    int size;
    int pad8;
    int pos;
    char pad10[0x534 - 0x10];

    void FUN_491860(char *dst, int count);
};

struct Session_490290
{
    char pad[0x60];
    int count;
    char pad64[0x6c - 0x64];
    unsigned int maxSize;
};

struct Pair_7d68e0
{
    short a;
    short b;
    char pad[16];
};

struct Entry_850b1c
{
    int value;
    int kind;
    char name[16];
    char c18;
    char c19;
    short pad1a;
    float f1c;
};

struct Global_77ff90
{
    void FUN_434eb0();
};

extern Global_77ff90 g_77ff90;

struct Net_659930
{
    char FUN_56ee70();
};

extern Reader_490290 g_63aa78[];
extern Session_490290 *g_7d68ac_s490290;
extern Session_490290 g_98a650;
extern Net_659930 g_659930;
extern char g_65a7a4[];
extern int g_7d68a4;
extern int g_850b30;
extern int g_850b34;
extern Pair_7d68e0 g_7d68e0[];
extern Entry_850b1c *g_850b1c_e490290;

// NONMATCHING: the EXE loads the entry pointer before the read value
char FUN_490290()
{
    if (!g_7d68ac_s490290)
        return 0;
    int id;
    for (int i = 0; i < 1; i++)
    {
        if (g_63aa78[i].size < 13)
            return 0;
        g_63aa78[i].pos = 5;
        if (i == 0)
        {
            int v;
            g_63aa78[0].FUN_491860((char *)&v, 4);
            id = v;
        }
        else
        {
            int other;
            g_63aa78[i].FUN_491860((char *)&other, 4);
            if (id != other)
                return 0;
        }
        unsigned int size;
        g_63aa78[i].FUN_491860((char *)&size, 4);
        if (size > g_7d68ac_s490290->maxSize)
            return 0;
    }
    if (g_659930.FUN_56ee70() & 1)
        return 1;
    g_63aa78[0].FUN_491860(g_65a7a4, 0x28);
    if (g_7d68ac_s490290 == &g_98a650)
        g_77ff90.FUN_434eb0();
    g_7d68a4 = id;
    g_7d68ac_s490290->count = 0;
    g_850b30 = g_7d68a4;
    unsigned char n;
    g_63aa78[0].FUN_491860((char *)&n, 1);
    int k;
    for (k = n; k > 0; k--)
    {
        Pair_7d68e0 *p = &g_7d68e0[g_7d68ac_s490290->count];
        short v;
        g_63aa78[0].FUN_491860((char *)&v, 2);
        p->b = v;
        p->a = v;
        g_7d68ac_s490290->count++;
    }
    g_63aa78[0].FUN_491860((char *)&n, 1);
    k = n;
    g_850b34 = k;
    if (k > 0)
    {
        int j = 0;
        do
        {
            g_63aa78[0].FUN_491860((char *)&n, 1);
            g_850b1c_e490290[j].kind = n;
            int value;
            g_63aa78[0].FUN_491860((char *)&value, 4);
            g_850b1c_e490290[j].value = value;
            char c;
            g_63aa78[0].FUN_491860(&c, 1);
            g_850b1c_e490290[j].c18 = c;
            char d;
            g_63aa78[0].FUN_491860(&d, 1);
            g_850b1c_e490290[j].c19 = d;
            float f;
            g_63aa78[0].FUN_491860((char *)&f, 4);
            g_850b1c_e490290[j].f1c = f;
            g_63aa78[0].FUN_491860(g_850b1c_e490290[j].name, 16);
            j++;
        } while (--k);
    }
    g_63aa78[0].size = 0;
    return 0;
}

KEEP_FUNCTION(FUN_490290)

extern char g_836d18;
extern signed char g_836d1c[8];
extern int g_67f638;
unsigned int FUN_4ef4e0();
int FUN_428880(int);
int FUN_427700(int);
int FUN_43fa90();
void FUN_43f8c0(int);
int FUN_4536f0(int);
int FUN_450240();
int FUN_46c500();
bool FUN_48b310();
bool FUN_48b350();

#define GROW_49b570(k) \
    if (g_836d1c[k] < t % 10 * 6) \
    { \
        g_836d1c[k]++; \
        g_836d18 = 1; \
    } \
    t /= 10;

void FUN_49b570()
{
    unsigned int t = FUN_4ef4e0();
    char prev = g_836d18;
    char done = 0;
    if (FUN_428880(g_67f638) == 4)
    {
        g_836d18 = 0;
        GROW_49b570(0)
        GROW_49b570(1)
        GROW_49b570(2)
        GROW_49b570(3)
        GROW_49b570(4)
        GROW_49b570(5)
        GROW_49b570(6)
        GROW_49b570(7)
    }
    if (prev == 1 && !g_836d18)
        done = 1;
    if (!FUN_427700(0x1a1) && done)
        FUN_424940(0x217);
    if (FUN_427700(0x1a1))
        return;
    if (g_780258 == 4)
    {
        if (FUN_43fa90())
            FUN_43f8c0(0x1b);
        return;
    }
    if (FUN_43fa90() || FUN_4536f0(4) || FUN_4536f0(8))
    {
        switch (FUN_450240())
        {
        case 2:
            FUN_43f8c0(0x23);
            return;
        case 6:
            FUN_43f8c0(0x1e);
            return;
        case 7:
            FUN_43f8c0(0x1b);
            return;
        }
        if (FUN_46c500() || (FUN_48b310() && FUN_48b350()))
            FUN_43f8c0(0x1b);
        else
            FUN_43f8c0(0x23);
    }
}

struct Reader_490030
{
    char *data;
    int size;
    int cap;
    int pos;
    char session[4];

    void FUN_491860(char *dst, int count);
};

struct Sub_490030
{
    char *data;
    int size;
    int cap;
    int pos;
    int pad10;
    unsigned short magic;
    short pad16;
    int pad18;
};

struct Target_490030
{
    char pad[0x11];
    char ready;
};

struct Session_490030
{
    char pad[7];
    char host;
    char pad8[0x5c - 8];
    Target_490030 *owner;
};

extern Session_490030 *g_7d68ac_s490030;
void FUN_4f4b80(Sub_490030 *, Target_490030 *);
void FUN_4f5910(Sub_490030 *, Target_490030 *);
void FUN_4f6020(Sub_490030 *, Target_490030 *);
void FUN_4f5970(Sub_490030 *, Target_490030 *);
void FUN_4f59f0(Sub_490030 *, Target_490030 *);
void FUN_515700(Sub_490030 *);
char FUN_516c10(int, Sub_490030 *, Target_490030 *, char *);
char FUN_516cf0(int, Sub_490030 *, char *);
char FUN_516ac0(int, Sub_490030 *, char *);
char FUN_515c30(int, Sub_490030 *);

char __stdcall FUN_490030(Reader_490030 *r, Target_490030 *t)
{
    unsigned short total;
    r->FUN_491860((char *)&total, 2);
    int limit = total + 2;
    int end = limit;
    if (r->pos < end)
    {
        do
        {
            unsigned char b = r->data[r->pos];
            int kind = b;
            b &= 0x9f;
            r->data[r->pos] = b;
            int len;
            if ((kind & 0x60) == 0x20)
            {
                len = (unsigned char)r->data[end - 1];
                end--;
            }
            else if ((kind & 0x60) == 0x40)
            {
                len = (unsigned char)r->data[--end] << 8;
                len |= (unsigned char)r->data[--end];
            }
            else
            {
                len = end - r->pos;
            }
            kind &= ~0x60;
            Sub_490030 sub;
            sub.data = r->data + r->pos;
            sub.cap = len;
            sub.magic = 0xa1ef;
            sub.size = len;
            sub.pos = 1;
            if (kind == 0x15)
                goto fail;
            if (kind == 0x19)
            {
                if (t)
                    FUN_4f4b80(&sub, t);
            }
            else if (kind == 0x17)
            {
                if (!t)
                    goto fail;
                FUN_4f5910(&sub, t);
            }
            else if (kind == 0x18)
            {
                if (t)
                    FUN_4f6020(&sub, t);
            }
            else if (kind == 0x1c)
            {
                if (t)
                    FUN_4f5970(&sub, t);
            }
            else if (kind == 0x1d)
            {
                if (t)
                    FUN_4f59f0(&sub, t);
            }
            else if (kind == 0x16)
            {
                if (t)
                    FUN_515700(&sub);
                return 1;
            }
            else if (kind == 0x13)
            {
                char flag;
                ((Reader_490030 *)&sub)->FUN_491860(&flag, 1);
                if (flag == 1 && t)
                    t->ready = 1;
            }
            else if (g_7d68ac_s490030->host)
            {
                if (t)
                {
                    if (!FUN_516c10(kind, &sub, t, r->session))
                        goto fail;
                }
                else if (!FUN_516cf0(kind, &sub, r->session) && !FUN_516ac0(kind, &sub, r->session))
                {
                    goto fail;
                }
            }
            else if (t == g_7d68ac_s490030->owner)
            {
                if (!FUN_515c30(kind, &sub))
                    goto fail;
            }
            r->pos += len;
        } while (r->pos < end);
    }
    if (r->size > limit)
        goto fail;
    return 1;
fail:
    return 0;
}

KEEP_FUNCTION(FUN_490030)
