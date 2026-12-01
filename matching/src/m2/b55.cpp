#include "matching.h"
#include <string.h>

unsigned char FUN_456d60();
unsigned char FUN_455ad0();
char FUN_48b140();
char FUN_48b160();
char FUN_4579e0(int i);
int FUN_4579f0(int i);
void FUN_440110(int, int);
void FUN_49fa80(int a, char b, int c, char d, int e);
extern int g_680ad4;
extern int g_780258;
extern unsigned char g_59c6b0[][8];

// NONMATCHING: register allocation (id/car swap esi/edi), car kept in edi across calls
void FUN_440380()
{
    unsigned char mode = FUN_456d60();
    unsigned char *row = g_59c6b0[FUN_455ad0()];
    for (int i = 0; i < g_680ad4; i++)
    {
        int id = i + 8;
        unsigned char car = *row++;
        char lo;
        unsigned char hi;
        if (mode <= 1 && g_780258 != 4)
        {
            if (id > 8)
                continue;
            lo = FUN_48b140();
            hi = FUN_48b160();
        }
        else
        {
            if (id >= mode + 8)
                continue;
            int k = car;
            lo = FUN_4579e0(k);
            hi = FUN_4579f0(k);
        }
        unsigned char n;
        if (hi < 1)
            n = 1;
        else if (hi > 8)
            n = 8;
        else
            n = hi;
        int code;
        if (id == 8)
        {
            code = 0x4081;
            FUN_440110(id, 0x26);
        }
        else if (g_780258 == 4)
        {
            code = 0x40a3;
            FUN_440110(id, 0x67);
        }
        else
        {
            code = 0x40a3;
            FUN_440110(id, 0x54);
        }
        FUN_49fa80(id, car, lo, n, code);
    }
}

KEEP_FUNCTION(FUN_440380)

void FUN_4c50f0(float v);
void FUN_4c5100(float v);
void FUN_4c5110();
char FUN_4c50c0();
void FUN_4c50d0();
extern float g_62806c;

struct Fade_441020
{
    char pad0[0x264];
    float a;
    float a_from;
    float a_to;
    float b;
    float b_from;
    float b_to;
    int step;
    int steps;

    void FUN_441020();
};

void Fade_441020::FUN_441020()
{
    if (a != a_to || b != b_to)
    {
        int s = step + 1;
        float t = (float)s / (float)steps;
        float u = g_62806c - t;
        float v = a_from * u + a_to * t;
        a = v;
        b = b_from * u + b_to * t;
        step = s;
        FUN_4c50f0(v);
        FUN_4c5100(b);
        if (a == g_62806c)
            FUN_4c5110();
        if (a > g_62806c && !FUN_4c50c0())
            FUN_4c50d0();
    }
}

KEEP_METHOD(void, Fade_441020, FUN_441020, ())

struct Info_4885a0
{
    char pad0[0x11];
    char kind;
};

struct Car_4885a0
{
    Info_4885a0 *info;
};

struct Slot_4885a0
{
    int index;
};

struct Model_4885a0
{
    void FUN_4f2280(int);
    void FUN_4f1d30(int);
    void FUN_4f2520();
    void FUN_4f1e60(int);
    int FUN_4f1e70();
    void FUN_4f1e80(int, int);
    void FUN_4f2320(int, int, float);
    void FUN_4f2320(int, float, float);
    void FUN_4f1d30(float);
    const char *FUN_4f1f00();
    void *FUN_4f1ec0(int);
    int f0;
    unsigned int key;
    unsigned int f8;
    char padc[0xa4 - 0xc];
};

extern Car_4885a0 g_799d18;
extern Model_4885a0 g_82f5f0[];
extern int g_82f5a4;
extern short g_82f5a8;
extern char g_82f5aa;
extern char g_82f5ab;
extern char g_82f5ac;
extern char g_82f5ad;
extern char g_82f5ae;
extern int g_82f5bc;
extern int g_82f5c0;
extern int g_82f234;
extern int g_82f238;
extern int g_82f23c;
extern int g_82f5dc;
extern int g_82f5e0;
int FUN_45b380(char c);
void FUN_487810(Slot_4885a0 *o);
int FUN_487f50();
void FUN_487c30(Slot_4885a0 *o, char v);
bool FUN_487940(unsigned int v);
void FUN_5148d0(const Slot_4885a0 *s);
void FUN_5148f0(const Slot_4885a0 *s);
void FUN_4880c0();

void FUN_4886b0(Slot_4885a0 *slot)
{
    if (g_82f5f0[slot->index].FUN_4f1e70())
    {
        Model_4885a0 *m = &g_82f5f0[slot->index];
        m->FUN_4f2320(0x6004b, 0, 10.0f);
        m->FUN_4f1e60(-1);
        g_82f5a4 = 0;
        g_82f5a8 = 0;
    }
}

// NONMATCHING: the EXE sign-extends the kind byte into eax (FUN_45b380 likely takes int)
void FUN_4885a0(Slot_4885a0 *slot)
{
    int r = FUN_45b380(g_799d18.info->kind);
    FUN_487810(slot);
    FUN_487c30(slot, FUN_487f50());
    Model_4885a0 *m = &g_82f5f0[slot->index];
    if (g_780258 == 2)
    {
        if (r)
            m->FUN_4f2280(0x6004b);
        else
            m->FUN_4f2280(0x260012);
    }
    else
        m->FUN_4f2280(0x25000c);
    m->FUN_4f1d30(0);
    m->FUN_4f2520();
    m->FUN_4f1d30(0);
    m->FUN_4f1e60(-1);
    g_82f5a4 = 10;
    g_82f5a8 = 0;
    g_82f5aa = 0;
    g_82f5ab = 0;
    g_82f5ac = 0;
    g_82f5ad = 0;
    g_82f5ae = 0;
    g_82f5bc = 0;
    g_82f5c0 = 0;
    if (FUN_487940(m->key))
        FUN_5148d0(slot);
    else
        FUN_5148f0(slot);
    g_82f234 = 0;
    g_82f238 = 0;
    g_82f23c = 0;
    g_82f5dc = 0;
    g_82f5e0 = 0;
    FUN_4880c0();
}

KEEP_FUNCTION(FUN_4885a0)

struct Vec3_488710
{
    float x, y, z;
};

struct Cam_654760
{
    int v[6];
};

struct Slot_488710
{
    int index;
    int pad4[3];
    float mat[16];
};

extern int g_78024c;
extern Cam_654760 g_654760[];
extern Vec3_488710 g_5c1564[];
extern Vec3_488710 g_5c15dc[];
extern int g_6547d8[];
extern Cam_654760 *g_82f11c;
struct View_82f2fc
{
    Vec3_488710 pos;
    char padc[0x7c - 0xc];
    Vec3_488710 rot;
};

extern View_82f2fc g_82f2fc;
extern int g_82f5d4;
extern int g_82f5e4;
extern int g_82f5e8;
void FUN_487810(Slot_488710 *o);
void FUN_487c30(Slot_488710 *o, char v);
void FUN_409f30();
void FUN_40a2d0(const Vec3_488710 *v);
void FUN_40a440(float angle);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_402100();

void FUN_488710(Slot_488710 *slot)
{
    int t = g_78024c;
    FUN_487810(slot);
    if (t == 1 || t == 3)
        FUN_487c30(slot, 3);
    else
        FUN_487c30(slot, 4);
    g_82f11c = &g_654760[t];
    g_82f5d4 = g_6547d8[t];
    g_82f2fc.pos = g_5c1564[t];
    g_82f5e4 = 0;
    g_82f5e8 = 0;
    g_82f2fc.rot = g_5c15dc[t];
    Model_4885a0 *m = &g_82f5f0[slot->index];
    m->FUN_4f2280(g_82f5d4);
    m->FUN_4f1e60(0);
    FUN_409f30();
    FUN_40a2d0(&g_82f2fc.pos);
    FUN_40a440(g_82f2fc.rot.z);
    FUN_40a410(g_82f2fc.rot.y);
    FUN_40a3e0(g_82f2fc.rot.x);
    FUN_40a0d0(slot->mat);
    FUN_40a010();
    FUN_402100();
}

KEEP_FUNCTION(FUN_488710)

struct Keys_446d90
{
    char state;
    char flags[7];
    int keys[32][8];
    int row;

    void FUN_446c50(int);
    void FUN_446cf0();
    bool FUN_446d90(int a0, int b0, int a1, int b1, int a2, int b2, int a3, int b3);
};

bool Keys_446d90::FUN_446d90(int a0, int b0, int a1, int b1, int a2, int b2, int a3, int b3)
{
    if (keys[row][0] != a0)
    {
        FUN_446c50(0);
        flags[0] = 1;
        keys[row][0] = a0;
    }
    if (keys[row][1] != a1)
    {
        FUN_446c50(1);
        flags[1] = 1;
        keys[row][1] = a1;
    }
    if (keys[row][2] != a2)
    {
        FUN_446c50(2);
        flags[2] = 1;
        keys[row][2] = a2;
    }
    if (keys[row][3] != a3)
    {
        FUN_446c50(3);
        flags[3] = 1;
        keys[row][3] = a3;
    }
    keys[row][4] = b0;
    keys[row][5] = b1;
    keys[row][6] = b2;
    keys[row][7] = b3;
    FUN_446cf0();
    return true;
}

KEEP_METHOD(bool, Keys_446d90, FUN_446d90, (int, int, int, int, int, int, int, int))

struct Mode_445310
{
    int FUN_48f4e0();
    int FUN_564c90();
    virtual void v0(int);
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct List_445310
{
    Mode_445310 *items[32];
    int count;

    void FUN_441410(int index);
};

struct Game_445310
{
    char pad0[0x284];
    Mode_445310 *stack[0x80];
    int depth;
    Mode_445310 *mode;
    char started;
    char pad48d[3];
    Mode_445310 *next;
    char queued;
    char pad495[3];
    List_445310 list;

    void FUN_4430b0();
    void FUN_441200(Mode_445310 *m);
    void FUN_443fa0(int id);
    void FUN_444f40();
    int FUN_445310(int cmd, int arg);
    char FUN_441260();
    Mode_445310 *FUN_443eb0(int id);
    void FUN_444530();
};

int Game_445310::FUN_445310(int cmd, int arg)
{
    int id = 0x53;
    switch (cmd)
    {
    case 0:
        id = stack[depth - 1]->FUN_48f4e0();
        FUN_444f40();
        break;
    case 1:
        id = mode->FUN_48f4e0();
        FUN_4430b0();
        break;
    case 2:
        id = next->FUN_48f4e0();
        FUN_441200(next);
        next = 0;
        queued = 0;
        break;
    case 3:
        if (list.items[0]->FUN_564c90() == 0x46 || list.items[0]->FUN_564c90() == 0x48 ||
            list.items[0]->FUN_564c90() == 0x47)
            FUN_4430b0();
        id = list.items[0]->FUN_48f4e0();
        FUN_441200(list.items[0]);
        list.FUN_441410(0);
        break;
    }
    FUN_443fa0(id);
    return 0;
}

KEEP_METHOD(int, Game_445310, FUN_445310, (int, int))

extern char g_7d68cb;
extern char g_7d68d0;

void Game_445310::FUN_444530()
{
    char r = FUN_441260();
    int id;
    if (!r && !g_7d68cb)
        return;
    if (g_7d68cb)
    {
        g_7d68cb = 0;
        g_7d68d0 = 1;
        id = 0xf;
    }
    else
        id = 0xe;
    if (next && (id == next->FUN_564c90() || next->FUN_564c90() == 0xf))
        return;
    Mode_445310 *m = FUN_443eb0(id);
    if (!m)
        return;
    if (queued)
    {
        if (m->FUN_564c90() == 0xf)
        {
            if (m->FUN_564c90() == next->FUN_564c90())
                return;
            if (queued || started)
                FUN_4430b0();
            next = m;
            if (!m->v1())
            {
                FUN_441200(next);
                next = 0;
                return;
            }
        }
        else
        {
            FUN_441200(m);
            return;
        }
    }
    else
    {
        next = m;
        if (!m->v1())
        {
            FUN_441200(next);
            next = 0;
            return;
        }
    }
    queued = 1;
}

KEEP_METHOD(void, Game_445310, FUN_444530, ())

struct Mode_444350
{
    virtual ~Mode_444350();
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Setup_444350
{
    int kind;
    int data[0x83];
};

struct Stack_444350
{
    void FUN_4464f0();
};

struct Game_444350
{
    int pad0;
    Setup_444350 setup;
    char pad214[0x21c - 0x214];
    int mode;
    char depth;
    char a[32];
    char b[32];
    char pad261[0x284 - 0x261];
    Mode_444350 *stack[0x80];
    int count;
    char pad488[0x51c - 0x488];
    Stack_444350 menus;

    void FUN_442e70();
    void FUN_4430b0();
    void FUN_444350();
};

extern Setup_444350 g_7b15d8;
extern char g_7b17ec;
void FUN_4eec80(Setup_444350 *);
void FUN_43f870(char value);
void FUN_4957e0();
void FUN_44da00(int, int);

void Game_444350::FUN_444350()
{
    FUN_4eec80(&setup);
    FUN_442e70();
    memcpy(&g_7b15d8, &setup, sizeof(Setup_444350));
    if (count > 0)
        g_7b17ec = 1;
    switch (setup.kind)
    {
    case 0:
    case 1:
        mode = 0xd;
        break;
    case 2:
        FUN_43f870(0);
        mode = 7;
        break;
    case 3:
        FUN_4957e0();
        FUN_44da00(0, 0);
        mode = 0xd;
        break;
    }
    FUN_4430b0();
    if (count > 0)
    {
        for (int i = 0; i < count; i++)
        {
            stack[i]->v4();
            Mode_444350 *m = stack[i];
            if (m)
            {
                m->v4();
                delete m;
                if (depth > 0)
                {
                    a[depth] = 0;
                    b[depth] = 0;
                    depth--;
                    menus.FUN_4464f0();
                }
            }
        }
        count = 0;
    }
}

KEEP_METHOD(void, Game_444350, FUN_444350, ())

struct Vec3_489850
{
    float x, y, z;
};

struct Mat_489850
{
    float m[16];
};

struct Slot_489850
{
    int index;
    unsigned int flags;
    int f8;
    char padc[4];
    Mat_489850 mat;
    Vec3_489850 pos;
    char pad5c[0x68 - 0x5c];
    int f68;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;
    int f80;
    signed char b84;
    signed char b85;
};

struct Car_489850
{
    int f0;
    unsigned int flags;
    char pad8[4];
    unsigned int fc;
    char pad10;
    signed char course;
    char pad12[0x4e - 0x12];
    short w4e;
    char pad50[0x5c - 0x50];
    int f5c;
    char pad60[0x68 - 0x60];
    int f68;
    char pad6c[0xb0 - 0x6c];
    Mat_489850 mb0;
    Vec3_489850 vf0;
    char padfc[0x184 - 0xfc];
    int f184;
    char pad188[0x1f4 - 0x188];
    unsigned int f1f4;
    char pad1f8[0x204 - 0x1f8];
    short w204;
    char pad206[0x248 - 0x206];
    unsigned int f248;
    char pad24c[0x2c8 - 0x24c];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned int f2f0;
    char pad2f4[4];
    float f2f8;
    char pad2fc[0x3f0 - 0x2fc];
    int f3f0;
    char pad3f4[0xd18 - 0x3f4];
    int fd18;
};

struct Gfx_7f9460
{
    int FUN_55a930();
};

struct Course_5c0c70
{
    int a;
    int f4;
    int b;
    int c;
};

extern Gfx_7f9460 g_7f9460;
extern Car_489850 *g_799d18_c489850;
extern Course_5c0c70 g_5c0c70[];
extern int g_5c0bf8[];
extern int g_82f588;
extern short g_82f58c;
extern float g_65474c;
extern float g_654750;
void FUN_409f90(const Mat_489850 *m);
void FUN_40a220(const Vec3_489850 *v);
Vec3_489850 *FUN_46bc10(Car_489850 *c, int i);
void FUN_40a2d0(const Vec3_489850 *v);
void FUN_40a0d0(Mat_489850 *m);
void FUN_40a010();
void FUN_46bc30(Car_489850 *c, float angle, Vec3_489850 *a, Vec3_489850 *b);
float __fastcall FUN_4493a0(int v);
void FUN_40ef70(Vec3_489850 *a, const Vec3_489850 *b);
void FUN_487b70(Slot_489850 *slot, int id, int arg);
void FUN_488450(Slot_489850 *slot);

void FUN_488af0(Car_489850 *car, Slot_489850 *slot, int which)
{
    FUN_409f90(&car->mb0);
    FUN_40a220(&car->vf0);
    Vec3_489850 v = *FUN_46bc10(car, which);
    if (g_7f9460.FUN_55a930() && (car->flags & 1))
        v.y += (float)car->fd18 * 0.033333335f;
    FUN_40a2d0(&v);
    FUN_40a0d0(&slot->mat);
    FUN_40a010();
}

// NONMATCHING: register choice for the sound ids (EXE: ecx/eax with the state store before the pushes) (0.89)
void FUN_489850(Slot_489850 *slot)
{
    Car_489850 *car = g_799d18_c489850;
    Model_4885a0 *m = &g_82f5f0[slot->index];
    Course_5c0c70 *cs = &g_5c0c70[car->course];
    FUN_488af0(car, slot, 0);
    short a = car->w204;
    float t = (float)(a + 0x7fff) * 1.5259022e-05f;
    t *= 168.0f;
    Vec3_489850 b;
    Vec3_489850 c;
    FUN_46bc30(car, -(FUN_4493a0((int)((float)a * 0.55543685f)) * 9.5873802e-05f), &c, &b);
    Vec3_489850 p = *FUN_46bc10(car, 0);
    p.y = g_65474c + p.y;
    p.z = g_654750 + p.z;
    FUN_40ef70(&b, &p);
    FUN_40ef70(&c, &p);
    if (g_82f588 == 1)
    {
        if (g_82f58c > 0x78 && cs->a >= 0)
        {
            g_82f588 = 2;
            FUN_487b70(slot, cs->a, 0);
            g_82f58c = 0;
        }
        else if (t > 83.0f && 87.0f > t)
            g_82f58c++;
    }
    else if (g_82f588 == 2)
    {
        if (m->FUN_4f1e70())
        {
            g_82f588 = 4;
            m->FUN_4f2320(cs->b, t, 10.0f);
            m->FUN_4f1e60(0);
        }
    }
    else if (g_82f588 == 4)
    {
        if (g_82f58c > 0x78)
        {
            g_82f588 = 5;
            FUN_487b70(slot, cs->c, 0);
            g_82f58c = 0;
        }
        else if (t > 83.0f && 87.0f > t)
            g_82f58c++;
    }
    else if (g_82f588 == 5 || g_82f588 == 6 || g_82f588 == 7)
    {
        if (m->FUN_4f1e70())
        {
            g_82f588 = 1;
            m->FUN_4f2320(g_5c0bf8[car->course], t, 10.0f);
            m->FUN_4f1e60(0);
        }
    }
    else if (g_82f588 == 8)
        g_82f588 = 1;
    switch (g_82f588)
    {
    case 1:
        m->FUN_4f1d30(t);
        break;
    case 4:
        m->FUN_4f1d30(t);
        break;
    }
    FUN_488450(slot);
}
KEEP_FUNCTION(FUN_489850)

struct Line_488dd0
{
    int intro;
    int retry;
    int outro;
};

struct Talk_488dd0
{
    Line_488dd0 *first;
    Line_488dd0 *second;
};

extern int g_82f59c;
extern unsigned char g_79fcaf;
extern int g_82f590;
extern int g_82f594;
extern Talk_488dd0 *g_82f598;
extern signed char g_82f2f8;
extern signed char g_82f2f9;
extern int g_5c1488[];
extern int g_5c1468[];
extern int g_5c1448[];
extern int g_5c0e50[];
extern int g_5c0e60[];
extern int g_5c0e70[];
extern int g_5c0e80[];
extern int g_5c0e90[];
extern int g_5c0b80[];
extern int g_5c1270[];
extern int *g_654688[];
extern int g_5c0f00[];
extern Talk_488dd0 g_5c0e9c[];
extern Talk_488dd0 g_5c0ebc[];
extern Talk_488dd0 g_5c0edc[];
int FUN_45b380_u(unsigned char c);
short FUN_49b2d0();
int FUN_44ff10_s();
int FUN_44fe70_s();
int FUN_450240_s();
unsigned char FUN_455ad0_s();
unsigned char FUN_45a2b0_s(int);
int FUN_455c10_s();
int FUN_44bce0_s();
int FUN_44bd20_s();
int FUN_450160_s();
void FUN_450650_s(int *, int *);
unsigned FUN_450580_s();
int FUN_451350_s(int);
unsigned FUN_47fbd0_s(int, int, int);
unsigned FUN_417f70_s();
int FUN_450380_s(int);
int FUN_44dc50_s(int);
extern "C" void __cdecl srand(unsigned int);
extern "C" int __cdecl rand();
extern "C" int __cdecl abs(int);
#pragma intrinsic(abs)

// NONMATCHING: navigator voice state machine; register choice and block order differ (0.89)
void FUN_488dd0(Slot_489850 *slot)
{
    Model_4885a0 *m = &g_82f5f0[slot->index];
    int v = g_780258;
    Car_489850 *car = g_799d18_c489850;
    Course_5c0c70 *cs = &g_5c0c70[car->course];
    int r = FUN_45b380_u(car->course);
    if (!car->f5c)
        g_82f59c = 0;
    FUN_488af0(car, slot, 0);
    short a = car->w204;
    float t = (float)(a + 0x7fff) * 1.5259022e-05f;
    t *= 168.0f;
    Vec3_489850 b;
    Vec3_489850 c;
    FUN_46bc30(car, -(FUN_4493a0((int)((float)a * 0.55543685f)) * 9.5873802e-05f), &c, &b);
    Vec3_489850 p = *FUN_46bc10(car, 0);
    p.y = g_65474c + p.y;
    p.z = g_654750 + p.z;
    FUN_40ef70(&b, &p);
    FUN_40ef70(&c, &p);
    int mode = g_79fcaf & 3;
    if (g_82f588 == 8)
    {
        if (FUN_49b2d0() <= 0x77)
            g_82f588 = 1;
    }
    else if (mode == 2 && FUN_44ff10_s())
    {
        if (g_82f588 != 9)
        {
            g_82f588 = 9;
            g_82f590 = 0;
        }
    }
    else if (mode == 2 && (FUN_44fe70_s() || FUN_450240_s() == 4))
    {
        if (g_82f588 != 10)
        {
            int id;
            if (v == 1)
                id = 0x60000;
            else if (v == 2)
                id = 0x6003c;
            else if (v == 0 || v == 7)
                id = 0x60044;
            else if (v == 3 || v == 4)
            {
                int k = FUN_45a2b0_s(FUN_455ad0_s());
                if (k > 3)
                    k = 3;
                if (k > 0)
                {
                    int j = FUN_455c10_s();
                    j = (j == 1 || j == 4) ? 0 : 1;
                    if (r)
                        id = g_5c1468[k + j * 4];
                    else
                        id = g_5c1448[k + j * 4];
                }
                else
                    id = g_5c1488[car->course];
            }
            else
                goto set10;
            FUN_487b70(slot, id, -1);
        set10:
            g_82f588 = 10;
        }
    }
    else if (slot->f68 > 0)
    {
        m->FUN_4f2320(slot->f68, 0, 20.0f);
        m->FUN_4f1e60(0);
        slot->f68 = -2;
    }
    else if (slot->f68 == -2)
    {
        if (m->FUN_4f1e70())
            slot->f68 = -1;
    }
    else if (car->f2f8 > 0.0f)
    {
        if (g_82f588 != 6 && g_82f588 != 7)
        {
            switch ((car->f2f0 >> 2) & 0x1f)
            {
            case 1:
            case 3:
            case 4:
            case 6:
            case 7:
                g_82f588 = 7;
                if (g_780258 == 0 || v == 7)
                    goto plain;
                if (g_780258 == 2)
                    FUN_487b70(slot, g_5c0e70[g_82f2f8 + r * 2], 0);
                else
                    FUN_487b70(slot, g_5c0e80[g_82f2f8 + r * 2], 0);
                break;
            case 15:
                g_82f588 = 7;
                if (g_780258 == 0 || v == 7)
                    goto plain;
                if (g_780258 == 2)
                    FUN_487b70(slot, g_5c0e70[g_82f2f8 + r * 2], 0);
                else
                    FUN_487b70(slot, g_5c0e80[g_82f2f8 + r * 2], 0);
                break;
            default:
                g_82f588 = 6;
                if (g_780258 == 0 || v == 7)
                {
                plain:
                    FUN_487b70(slot, 0x6005a, 0);
                    break;
                }
                if (g_780258 == 2)
                    FUN_487b70(slot, g_5c0e50[g_82f2f9 + r * 2], 0);
                else
                    FUN_487b70(slot, g_5c0e60[g_82f2f9 + r * 2], 0);
                break;
            }
        }
    }
    else if (FUN_44bce0_s() && g_82f588 != 0xd && !g_82f59c)
    {
        int k = FUN_44bd20_s();
        if (k >= 0)
        {
            int id;
            if (g_780258 == 0 || v == 7)
                id = g_5c1270[car->course];
            else
                id = g_654688[k][car->course];
            if (id >= 0)
            {
                FUN_487b70(slot, id, 0);
                g_82f588 = 0xd;
            }
            g_82f59c = 1;
        }
    }
    else if (g_82f588 != 0xc && (g_780258 == 0 || g_780258 == 7) && !r && FUN_450160_s())
    {
        int sector;
        FUN_450650_s(&r, &sector);
        unsigned e = FUN_450580_s();
        if (e < FUN_47fbd0_s(r, 3, FUN_451350_s(r)))
        {
            srand(FUN_417f70_s());
            int i = (int)((float)rand() * 6.1037019e-05f);
            m->FUN_4f2320(g_5c0e90[i], 0, 10.0f);
            m->FUN_4f1e60(0);
            g_82f588 = 0xc;
        }
    }
    else if (g_82f588 == 1)
    {
        if (g_82f58c > 0x78 && cs->a >= 0)
        {
            g_82f588 = 2;
            FUN_487b70(slot, cs->a, 0);
            g_82f58c = 0;
        }
        else if (t > 83.0f && 87.0f > t)
            g_82f58c++;
    }
    else if (g_82f588 == 2)
    {
        if (m->FUN_4f1e70())
        {
            g_82f588 = 4;
            m->FUN_4f2320(cs->b, t, 10.0f);
            m->FUN_4f1e60(0);
        }
    }
    else if (g_82f588 == 4)
    {
        if (g_82f58c > 0x78)
        {
            g_82f588 = 5;
            FUN_487b70(slot, cs->c, 0);
            g_82f58c = 0;
        }
        else if (t > 83.0f && 87.0f > t)
            g_82f58c++;
    }
    else if (g_82f588 == 5 || g_82f588 == 6 || g_82f588 == 7 || g_82f588 == 0xc)
    {
        if (m->FUN_4f1e70())
        {
            g_82f588 = 1;
            m->FUN_4f2320(g_5c0b80[car->course], t, 10.0f);
            m->FUN_4f1e60(0);
        }
    }
    switch (g_82f588)
    {
    case 1:
        m->FUN_4f1d30(t);
        break;
    case 4:
        m->FUN_4f1d30(t);
        break;
    case 9:
        switch (g_82f590)
        {
        case 0:
        {
            int s = g_5c0f00[car->course];
            if (FUN_44dc50_s(FUN_450380_s(8)) == 0x1b)
            {
                g_82f590 = 1;
                g_82f598 = &g_5c0ebc[s];
            }
            else
            {
                Talk_488dd0 *tk;
                if (FUN_44dc50_s(FUN_450380_s(8)) == 0x1a || FUN_44dc50_s(FUN_450380_s(8)) == 0x1c)
                    tk = &g_5c0edc[s];
                else
                    tk = &g_5c0e9c[s];
                g_82f590 = 1;
                g_82f598 = tk;
            }
            break;
        }
        case 1:
        {
            Line_488dd0 *l = g_82f598->first;
            g_82f594 = 0xf0;
            if (!l)
                g_82f590 = 4;
            else if (l->intro >= 0)
            {
                FUN_487b70(slot, l->intro, 0);
                g_82f590 = 2;
            }
            else
            {
                g_82f594 = -1;
                g_82f590 = 2;
            }
            break;
        }
        case 2:
        {
            Talk_488dd0 *tk = g_82f598;
            if (!m->FUN_4f1e70() && g_82f594 >= 0)
            {
                if (g_82f594 == 0)
                    g_82f590 = (tk->first->outro < 0) + 3;
                else
                    g_82f594--;
            }
            else
            {
                FUN_487b70(slot, tk->first->retry, -1);
                g_82f594 = 0xf0;
            }
            break;
        }
        case 3:
            FUN_487b70(slot, g_82f598->first->outro, 0);
            g_82f590 = 4;
            g_82f594 = 0x78;
            break;
        case 4:
            if (g_82f594-- < 0 || m->FUN_4f1e70())
                g_82f590 = 5;
            break;
        case 5:
        {
            Line_488dd0 *l = g_82f598->second;
            g_82f594 = 0x168;
            if (!l)
                g_82f590 = 8;
            else if (l->intro >= 0)
            {
                FUN_487b70(slot, l->intro, 0);
                g_82f590 = 6;
            }
            else
            {
                g_82f594 = -1;
                g_82f590 = 6;
            }
            break;
        }
        case 6:
        {
            Talk_488dd0 *tk = g_82f598;
            if (!m->FUN_4f1e70() && g_82f594 >= 0)
            {
                if (g_82f594 == 0)
                    g_82f590 = (tk->second->outro < 0) + 7;
                else
                    g_82f594--;
            }
            else
            {
                FUN_487b70(slot, tk->second->retry, -1);
                g_82f594 = 0x168;
            }
            break;
        }
        case 7:
            FUN_487b70(slot, g_82f598->second->outro, 0);
            g_82f590 = 8;
            break;
        }
        break;
    case 13:
        if (m->FUN_4f1e70() || car->f5c != 1)
        {
            FUN_487b70(slot, g_5c0b80[car->course], 0);
            g_82f588 = 1;
        }
        break;
    }
    if (!(m->f8 & 0x20))
    {
        if (FUN_487940(m->key))
            FUN_5148d0((const Slot_4885a0 *)slot);
        else
            FUN_5148f0((const Slot_4885a0 *)slot);
    }
    FUN_488450(slot);
}
KEEP_FUNCTION(FUN_488dd0)

struct Lines_489a90
{
    int *p;
    int n;
};

struct Set_489a90
{
    Lines_489a90 l[8];
};

struct Tri_489a90
{
    int a;
    int b;
    int c;
};

struct Racer_79dd50
{
    Car_489850 *car;
    char pad4[0x38];
};

extern Set_489a90 g_5c1018;
extern Set_489a90 g_5c0fd8;
extern Set_489a90 g_5c1150;
extern Set_489a90 g_5c1110;
extern int g_5c0fb0[];
extern int g_5c0fd0[];
extern int g_5c10e8[];
extern int g_5c1108[];
extern int g_5c1190[];
extern int g_5c119c[];
extern int g_5c1500[];
extern int g_5c1520[];
extern int g_5c13d8[];
extern int g_5c1410[];
extern int g_5c1540[];
extern int g_5c1548[];
extern int g_5c1550[];
extern int g_5c1264[];
extern Tri_489a90 g_5c1058[];
extern Tri_489a90 g_6545c8[];
extern Tri_489a90 g_654628[];
extern Tri_489a90 g_5c11b0[];
extern Racer_79dd50 g_79dd50[26];
extern unsigned char g_79fc62[26];
extern int g_82f5b0;
extern int g_82f5b4;
extern Tri_489a90 *g_82f5b8;
extern int g_654758;
extern int g_654754;
int FUN_44c940_s(int);
int FUN_46c530_s();
int FUN_45c440_s();
unsigned short FUN_45bf30_s(int);
void FUN_424940_s(int);
void FUN_488d80_s();
void FUN_487bb0(Slot_489850 *slot, int id, int arg);

// NONMATCHING: co-driver commentary state machine; 3052 keeps the state in other registers and lays out the reset paths differently (0.64)
void FUN_489a90(Slot_489850 *slot)
{
    int v = g_780258;
    Car_489850 *car = g_799d18_c489850;
    Model_4885a0 *m = &g_82f5f0[slot->index];
    int r = FUN_45b380_u(car->course);
    int q = FUN_451350_s(FUN_44c940_s(car->f68));
    Set_489a90 *T;
    int *A;
    int *B;
    int *C;
    if (v == 2)
    {
        T = r ? &g_5c1018 : &g_5c0fd8;
        A = g_5c0fb0;
        B = g_5c0fd0;
    }
    else
    {
        T = r ? &g_5c1150 : &g_5c1110;
        A = g_5c10e8;
        B = g_5c1108;
    }
    C = (slot->f8 == 9 || slot->f8 == 10) ? g_5c1190 : g_5c119c;
    int n = 0;
    if (v == 1 && !r && car->f5c == v && !g_82f5bc)
    {
        for (int i = 0; i < 26; i++)
        {
            if ((g_79fc62[i] & 3) == 2 && g_79dd50[i].car->f5c == 4 && g_79dd50[i].car->f3f0)
                n++;
        }
        if (n == 5)
            g_82f5bc = 1;
    }
    if (!car->f5c)
    {
        g_82f5bc = 0;
        g_82f5c0 = 0;
    }
    FUN_488af0(car, slot, 1);
    if (FUN_46c530_s())
    {
        FUN_488450(slot);
        return;
    }
    int mode = g_79fcaf & 3;
    int st;
    int id;
    if (g_82f5a4 == 10)
    {
        g_82f5a4 = 0;
        slot->f6c = -1;
        slot->f74 = -1;
        goto check;
    }
    if (mode == 2)
    {
        if (FUN_44ff10_s())
        {
            if (g_82f5a4 != 11)
            {
                g_82f5a4 = 11;
                g_82f5b0 = 0;
            }
            goto reset;
        }
        if (FUN_44fe70_s() || FUN_450240_s() == 4)
        {
            if (g_82f5a4 != 12)
            {
                if (v == 1)
                    FUN_487b70(slot, 0x60036, -1);
                else if (v == 2 || g_780258 == 0 || g_780258 == 7)
                    FUN_487b70(slot, 0x60006, -1);
                else if (v == 3 || v == 4)
                {
                    int k = FUN_45a2b0_s(FUN_455ad0_s());
                    if (k < 0)
                        k = 0;
                    else if (k > 3)
                        k = 3;
                    if (k || !r)
                    {
                        int j = FUN_455c10_s();
                        j = (j == 1 || j == 4) ? 0 : 1;
                        char c = car->course;
                        if (c == 5 || c == 3 || c == 9)
                            FUN_487b70(slot, g_5c1520[k + j * 4], -1);
                        else
                            FUN_487b70(slot, g_5c1500[k + j * 4], -1);
                    }
                }
                g_82f5a4 = 12;
            }
            goto reset;
        }
    }
    if (car->f2c8 > 0.0f)
    {
        if (g_82f5a4 != 8)
        {
            switch ((car->f2f0 >> 2) & 0x1f)
            {
            case 7:
                g_82f5a4 = 8;
                break;
            case 1:
                g_82f5a4 = 8;
                FUN_487b70(slot, 0x6005f, 0);
                if (g_780258 != 2)
                    FUN_424940_s(C[0]);
                break;
            case 2:
                g_82f5a4 = 8;
                FUN_487b70(slot, 0x6005f, 0);
                if (g_780258 != 2)
                    FUN_424940_s(C[1]);
                break;
            case 5:
                g_82f5a4 = 8;
                FUN_487b70(slot, 0x6005f, 0);
                if (g_780258 != 2)
                    FUN_424940_s(C[2]);
                break;
            }
        }
        goto reset;
    }
    if (car->f2f8 > 0.0f)
    {
        if (g_82f5a4 != 6 && g_82f5a4 != 7)
        {
            switch ((car->f2f0 >> 2) & 0x1f)
            {
            case 1:
            case 3:
            case 4:
            case 6:
            case 7:
                g_82f5a4 = 7;
                FUN_487b70(slot, T->l[7].p[g_82f2f8], 0);
                FUN_424940_s(B[g_82f2f8]);
                if (++g_82f2f8 >= T->l[7].n)
                    g_82f2f8 = 0;
                break;
            default:
                g_82f5a4 = 6;
                FUN_487b70(slot, T->l[6].p[g_82f2f9], 0);
                FUN_424940_s(A[g_82f2f9]);
                if (++g_82f2f9 >= T->l[6].n)
                    g_82f2f9 = 0;
                break;
            }
        }
        goto reset;
    }
    if (g_82f5a4 == 6 || g_82f5a4 == 7)
        goto check;
    if (car->flags & 0x30000)
        goto busy;
    if ((car->f248 & 0x10f407c) && g_82f5a4 != 0xe)
    {
        if (!(car->f248 & 4))
            FUN_487b70(slot, 0x220007, 0);
        else if (v != 2)
            FUN_487b70(slot, 0x230003, 0);
        else if (car->course == 3 || car->course == 9)
            FUN_487b70(slot, 0x220007, 0);
        else
            FUN_487b70(slot, 0x22000d, 0);
        g_82f5a4 = 0xe;
        goto reset;
    }
    if (FUN_450160_s())
    {
        if (!r)
        {
            g_82f5b0 = 1;
            g_82f5a4 = 0xf;
        }
        goto reset;
    }
    st = g_82f5a4;
    if (!car->f184 && car->f5c == 1 && st != 0xd)
    {
        if (v != 3 && v != 4)
            goto check;
        if (q == 2)
            goto check;
        FUN_487b70(slot, q ? 0x60030 : 0x60075, 0);
        g_82f5a4 = 0xd;
        goto reset;
    }
    if (v != 2 && FUN_44bce0_s() && g_82f5a4 != 0x10 && !g_82f5c0)
    {
        int k = FUN_44bd20_s();
        if (v == 3 || v == 4)
            id = g_5c13d8[k];
        else
            id = g_5c1410[k];
        if (id >= 0)
        {
            FUN_487b70(slot, id, 0);
            g_82f5a4 = 0x10;
        }
        g_82f5c0 = 1;
        goto check;
    }
    st = g_82f5a4;
    if (n == 5 && g_82f5bc && st != 0xd)
    {
        FUN_487b70(slot, 0x60070, 0);
        g_82f5a4 = 0xd;
        goto reset;
    }
    if ((n == 5 && g_82f5bc) || st == 0xd)
    {
        if (m->FUN_4f1e70() || car->f5c != 1)
        {
            g_82f5a4 = 0;
            FUN_487b70(slot, 0x6004b, -1);
            g_82f5a8 = 0;
        }
        goto reset;
    }
    if (slot->f68 >= 0)
    {
        g_82f5a4 = 9;
        if (slot->f68 != slot->f6c)
        {
            m->FUN_4f2320(slot->f68, 0, 20.0f);
            m->FUN_4f1e60(0);
            slot->f6c = slot->f68;
        }
        slot->f68 = -1;
        goto check;
    }
    if (slot->f70 >= 0)
    {
        g_82f5a4 = 9;
        if (r)
            slot->f70 = 1;
        if (slot->f70 != slot->f74)
        {
            m->FUN_4f2320(g_5c1058[slot->f70].a, 0, 20.0f);
            m->FUN_4f1e60(0);
            slot->f74 = slot->f70;
        }
        slot->f70 = -1;
        goto check;
    }
    if (st == 9)
    {
        if (m->FUN_4f1e70() && slot->f78 == 2)
        {
            g_82f5a4 = 0;
            g_82f5a8 = 0;
            goto reset;
        }
        goto check;
    }
    if ((car->flags & 0x1000) || ((car->fc & 1) && (((car->fc >> 4) & 0xf) == 5 || ((car->fc >> 4) & 0xf) < 3)))
    {
        if (st != 2)
        {
            g_82f5a4 = 2;
            if (!(car->flags & 0x1000) && !((car->fc & 1) && (car->fc & 0xf0) == 0x50))
            {
                if (car->course == 9)
                    FUN_487b70(slot, 0x6003d, 0);
                else
                    FUN_487b70(slot, g_5c1264[rand() > 0x3fff], 0);
            }
            else
            {
                if (car->course == 9)
                    id = 0x6003d;
                else if (r)
                    id = 0x6004b;
                else
                    id = T->l[2].p[g_82f5ab];
                FUN_487b70(slot, id, 0);
                if (++g_82f5ab >= T->l[2].n)
                    g_82f5ab = 0;
            }
            if (v == 3 || v == 4)
            {
                if (slot->f80 <= 0)
                {
                    FUN_424940_s(g_5c1540[slot->b84]);
                    if (++slot->b84 >= 2)
                        slot->b84 = 0;
                    slot->f80 = 0x5a;
                }
            }
            else if (v == 1 && slot->f80 <= 0)
            {
                if (++slot->b84 >= 2)
                    slot->b84 = 0;
                slot->f80 = 0x5a;
            }
        }
        goto reset;
    }
    if (car->flags & 0x2000)
    {
        if (st != 3)
        {
            g_82f5a4 = 3;
            if (r)
                FUN_487b70(slot, T->l[3].p[g_82f5ac % 2], 0);
            else
                FUN_487b70(slot, T->l[3].p[g_82f5ac], 0);
            if (++g_82f5ac >= T->l[3].n)
                g_82f5ac = 0;
            if ((v == 3 || v == 4) && slot->f80 <= 0)
            {
                FUN_424940_s(g_5c1548[slot->b85]);
                if (++slot->b85 >= 2)
                    slot->b85 = 0;
                slot->f80 = 0x96;
            }
        }
        goto reset;
    }
    if (car->f1f4 >= 100)
    {
        int a = abs(car->w4e);
        if (a > 0x2000 && a < 0x4000)
        {
            if (st == 5 || r)
                goto check;
            g_82f5a4 = 5;
            FUN_487b70(slot, T->l[5].p[g_82f5ae], 0);
            if (++g_82f5ae >= T->l[5].n)
                g_82f5ae = 0;
            goto reset;
        }
    }
    if (g_82f5a8 > 0xb4)
    {
        g_82f5a4 = 1;
        FUN_487b70(slot, T->l[1].p[g_82f5aa], 0);
        if (++g_82f5aa >= T->l[1].n)
            g_82f5aa = 0;
        g_82f5a8 = 0;
        goto reset;
    }
    if (v != 1)
        goto tick;
    if (g_82f23c)
    {
        if (slot->f80 <= 0)
        {
            FUN_424940_s(0x163);
            if (++slot->b84 >= 2)
                slot->b84 = 0;
            slot->f80 = 0x5a;
        }
        g_82f23c = 0;
    }
    goto check;
busy:
    if (g_82f5a4 != 4)
    {
        g_82f5a4 = 4;
        if (v != 2 || FUN_45c440_s() == 3)
            FUN_487b70(slot, 0x250003, 0);
        else if (car->flags & 0x10000)
            FUN_487b70(slot, 0x60024, 0);
        else
            FUN_487b70(slot, 0x60026, 0);
    }
reset:
    slot->f6c = -1;
    slot->f74 = -1;
check:
    if (v == 1 && (car->flags & 0x4000000) && (car->f2f0 & 2) && slot->f80 <= 0)
    {
        FUN_424940_s(g_5c1550[(unsigned)rand() % 5]);
        if (++slot->b84 >= 2)
            slot->b84 = 0;
        slot->f80 = 0x5a;
    }
tick:
    FUN_488d80_s();
    switch (g_82f5a4)
    {
    case 0:
        g_82f5a8++;
        break;
    case 1:
    case 2:
    case 3:
        FUN_4886b0((Slot_4885a0 *)slot);
        break;
    case 4:
        if (m->FUN_4f1e70())
        {
            if (!(car->flags & 0x30000))
            {
                g_82f5a4 = 0;
                g_82f5a8 = 0;
            }
            else if (v != 2 || FUN_45c440_s() == 3)
                FUN_487b70(slot, 0x250003, 0);
            else if (car->flags & 0x10000)
                FUN_487b70(slot, 0x60024, 0);
            else
                FUN_487b70(slot, 0x60026, 0);
        }
        break;
    case 5:
        if (m->FUN_4f1e70())
        {
            Lines_489a90 *l = &T->l[g_82f5a4];
            int a = abs(car->w4e);
            if (a > 0x2000 && a < 0x4000)
                FUN_487b70(slot, l->p[g_82f5ae], 0);
            else
            {
                g_82f5a4 = 0;
                FUN_487b70(slot, 0x6004b, -1);
                if (++g_82f5ae >= l->n)
                    g_82f5ae = 0;
                g_82f5a8 = 0;
            }
        }
        break;
    case 6:
    case 7:
        if (v != 2)
        {
            FUN_4886b0((Slot_4885a0 *)slot);
            break;
        }
        if (m->FUN_4f1e70())
        {
            FUN_487b70(slot, r ? 0x6004b : 0x60055, 0);
            g_82f5a4 = 0;
            g_82f5a8 = 0;
        }
        break;
    case 8:
        if (car->f2c8 == 0.0f && (car->f2f0 & 0x7c) == 0x1c)
        {
            g_82f5a4 = 7;
            FUN_487b70(slot, T->l[4].p[1], 0);
            FUN_424940_s(B[g_82f2f8]);
            if (++g_82f2f8 >= T->l[4].n)
                g_82f2f8 = 0;
        }
        break;
    case 9:
        if (m->FUN_4f1e70() && slot->f74 >= 0)
        {
            if (slot->f78 == 0)
            {
                slot->f78 = 1;
                m->FUN_4f2320(g_5c1058[slot->f74].b, 0, 2.0f);
                m->FUN_4f1e60(0);
            }
            else if (slot->f78 == 1)
            {
                if (slot->f7c)
                {
                    m->FUN_4f2320(g_5c1058[slot->f74].b, 0, 2.0f);
                    m->FUN_4f1e60(0);
                }
                else
                {
                    m->FUN_4f2320(g_5c1058[slot->f74].c, 0, 2.0f);
                    slot->f78 = 2;
                    m->FUN_4f1e60(0);
                }
            }
            else
                m->FUN_4f1e60(0);
        }
        break;
    case 11:
        switch (g_82f5b0)
        {
        case 0:
            if (v == 2)
            {
                int i = FUN_45bf30_s(4);
                if (r)
                    g_82f5b8 = &g_654628[i];
                else
                    g_82f5b8 = &g_6545c8[i];
                g_82f5b4 = -1;
                g_82f5b0 = (g_82f5b8->a < 0) + 1;
                break;
            }
            if (r)
                id = 0x25000c;
            else if ((v == 3 || v == 4) && FUN_455c10_s() != 1 && FUN_455c10_s() != 4)
                id = 0x60071;
            else
                id = 0x60049;
            FUN_487b70(slot, id, -1);
            g_82f5b0 = 8;
            break;
        case 1:
            FUN_487b70(slot, g_82f5b8->a, 0);
            g_82f5b4 = 0x168;
            g_82f5b0 = 2;
            break;
        case 2:
            if (!m->FUN_4f1e70() && g_82f5b4 >= 0)
            {
                if (g_82f5b4 == 0)
                    g_82f5b0 = 3;
                else
                    g_82f5b4--;
            }
            else
            {
                FUN_487b70(slot, g_82f5b8->b, -1);
                if (g_82f5b4 < 0)
                    g_82f5b0 = 8;
            }
            break;
        case 3:
            FUN_487b70(slot, g_82f5b8->c, 0);
            g_82f5b0 = 8;
            break;
        }
        break;
    case 14:
        if (m->FUN_4f1e70())
        {
            if (car->f248 & 0x10f407c)
            {
                if (!(car->f248 & 4))
                    id = 0x220007;
                else if (v == 2 && !r)
                    id = 0x22000d;
                else
                    id = 0x230003;
                FUN_487b70(slot, id, 0);
                g_82f5a4 = 0xe;
            }
            else
                FUN_4886b0((Slot_4885a0 *)slot);
        }
        break;
    case 15:
    {
        Tri_489a90 *e = &g_5c11b0[FUN_44c940_s(FUN_450380_s(8))];
        switch (g_82f5b0)
        {
        case 1:
            if (e->a < 0)
                FUN_4886b0((Slot_4885a0 *)slot);
            else
            {
                FUN_487b70(slot, e->a, 0);
                g_82f5b0 = 2;
            }
            break;
        case 2:
            if (m->FUN_4f1e70())
            {
                FUN_487bb0(slot, e->b, 0);
                g_82f5b0 = 3;
            }
            break;
        case 3:
            if (m->FUN_4f1e70())
            {
                if (e->c < 0)
                    FUN_4886b0((Slot_4885a0 *)slot);
                else
                {
                    FUN_487bb0(slot, e->c, 0);
                    g_82f5b0 = 8;
                }
            }
            break;
        case 8:
            if (m->FUN_4f1e70())
                FUN_4886b0((Slot_4885a0 *)slot);
            break;
        }
        break;
    }
    case 16:
        if (m->FUN_4f1e70() || car->f5c != 1)
            FUN_4886b0((Slot_4885a0 *)slot);
        break;
    }
    if (g_654758 && r)
    {
        m->FUN_4f1e80(0x2c, g_654754);
        m->FUN_4f1e80(0x1c, g_654754);
    }
    if (!(m->f8 & 0x20))
    {
        if (FUN_487940(m->key))
            FUN_5148d0((const Slot_4885a0 *)slot);
        else
            FUN_5148f0((const Slot_4885a0 *)slot);
    }
    if (slot->f80 > 0)
        slot->f80--;
    FUN_488450(slot);
}
KEEP_FUNCTION(FUN_489a90)

struct Cam_488820
{
    char pad0[0xf8];
    Vec3_489850 eye;
    Vec3_489850 at;
};

extern int g_78024c;
extern Cam_488820 *g_79f574_c488820;
extern float g_654850;
extern int g_82f5e4;
extern unsigned int g_82f5e8_r;
extern int *g_82f11c_r;
extern unsigned int g_6547d8_r[];
extern int g_6547ec[];
extern int g_654800[];
extern Vec3_489850 g_5c15a0[];
extern Vec3_489850 g_82f2fc_r;
extern float g_82f378;
extern float g_82f37c;
extern float g_82f380;
float FUN_40f140(const Vec3_489850 *a, const Vec3_489850 *b);
void FUN_40efa0(Vec3_489850 *out, const Vec3_489850 *a, const Vec3_489850 *b);
float FUN_40efd0(const Vec3_489850 *a, const Vec3_489850 *b);
short FUN_49b2d0();
const char *FUN_4f1f10(unsigned int id);
int FUN_487a30();

struct Mat_487a30
{
    float m[16];
};

struct Racer_487a30
{
    char pad0[0x14];
    Vec3_489850 pos;
    char pad20[0xb0 - 0x20];
    Mat_487a30 mat;
    char padf0[0x10f0 - 0xf0];
};

extern Racer_487a30 *g_799d18_c487a30;
extern unsigned char g_79fb50[];
extern float g_654858;
extern float g_654854;
void FUN_409ef0_s();
void FUN_40a170_s(const Mat_487a30 *m);
void FUN_40a820_s(Vec3_489850 *out, const Vec3_489850 *in);
void FUN_40a7d0_s(Vec3_489850 *out, const Vec3_489850 *in);
float FUN_40eeb0_s(Vec3_489850 *v);
void FUN_40a010_s();
extern "C" double __cdecl sqrt(double);

int FUN_487a30()
{
    Vec3_489850 fwd = {0.0f, 0.0f, -1.0f};
    Vec3_489850 up = {0.0f, 0.0f, 3.0f};
    Racer_487a30 *car = g_799d18_c487a30;
    int hit = 0;
    FUN_409ef0_s();
    for (int i = 0; i < 4; i++, car++)
    {
        if (g_79fb50[i] & 3)
        {
            float d = FUN_40f140(&car->pos, &g_82f2fc_r);
            float r = g_654858;
            if (d > r)
            {
                Vec3_489850 dir;
                Vec3_489850 top;
                Vec3_489850 to;
                FUN_40a170_s(&car->mat);
                FUN_40a820_s(&dir, &fwd);
                FUN_40a7d0_s(&top, &up);
                FUN_40efa0(&to, &g_82f2fc_r, &top);
                FUN_40eeb0_s(&to);
                float dot = FUN_40efd0(&to, &dir);
                float t = (float)sqrt(d * d - r * r);
                if (dot > t / d && g_654854 > d)
                    hit = 1;
            }
        }
    }
    FUN_40a010_s();
    return hit;
}
KEEP_FUNCTION(FUN_487a30)
void FUN_409f30();
void FUN_40a440(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a220(const void *v);
void FUN_402140();

void FUN_488820(Slot_489850 *slot)
{
    Cam_488820 *cam = g_79f574_c488820;
    Model_4885a0 *m = &g_82f5f0[slot->index];
    Vec3_489850 *pos = (Vec3_489850 *)&slot->mat.m[12];
    int mode = g_78024c;
    if (FUN_40f140(&cam->eye, pos) > g_654850)
    {
        slot->flags &= ~0x8000;
        return;
    }
    slot->flags |= 0x8000;
    Vec3_489850 v[2];
    FUN_40efa0(&v[1], &cam->at, &cam->eye);
    FUN_40efa0(&v[0], pos, &cam->eye);
    if (0.0f > FUN_40efd0(&v[1], &v[0]))
        return;
    if (FUN_49b2d0() > 0x77)
        m->FUN_4f1d30(0);
    if (m->FUN_4f1e70() && !g_82f5e4)
    {
        if (g_82f5e8_r == 0 && strcmp(m->FUN_4f1f00(), FUN_4f1f10(g_6547d8_r[mode])) == 0)
            m->FUN_4f2320(g_82f11c_r[g_82f5e8_r], 0.0f, 0.0f);
        else
            m->FUN_4f2320(g_82f11c_r[g_82f5e8_r], 0.0f, 20.0f);
        m->FUN_4f1e60(0);
        g_82f2fc_r = g_5c15a0[mode];
        if (++g_82f5e8_r >= 6)
            g_82f5e8_r = 0;
    }
    if (!g_82f5e4 && FUN_487a30() && FUN_49b2d0() < 1)
    {
        if (!strcmp(m->FUN_4f1f00(), FUN_4f1f10(g_6547d8_r[mode])))
            m->FUN_4f2320(g_6547ec[mode], 0.0f, 4.0f);
        else
            m->FUN_4f2320(g_654800[mode], 0.0f, 4.0f);
        g_82f5e4 = 1;
    }
    FUN_409f30();
    FUN_40a2d0(&g_82f2fc_r);
    FUN_40a440(g_82f380);
    FUN_40a410(g_82f37c);
    FUN_40a3e0(g_82f378);
    FUN_40a0d0(&slot->mat);
    FUN_40a010();
    FUN_488450(slot);
    void *part;
    if (mode != 1 && mode != 3)
        part = m->FUN_4f1ec0(0x1a);
    else
        part = m->FUN_4f1ec0(0x11);
    if (part)
    {
        FUN_409f90(&slot->mat);
        FUN_40a220(part);
        FUN_402140();
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_488820)
