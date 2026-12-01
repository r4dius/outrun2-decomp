#include "matching.h"
#include <math.h>
extern const float g_5c4744;
extern const float g_5a29dc;
extern const float g_6280e8;
extern const float g_5c4738;
extern const float g_5c4740;
extern const float g_6281c0;

struct Vec3_m3gq
{
    float x, y, z;
};

struct Part_m3gq
{
    int model;
    Vec3_m3gq pos;
};

struct Body_m3gq
{
    int main;
    int shadow;
    int light;
    int tail;
    int tail_on;
    int tail_brake;
    int blink_l;
    int blink_r;
    Vec3_m3gq plate;
    Vec3_m3gq beacon;
    Part_m3gq wheel[6];
    char pad98[4];
    Part_m3gq *extras;
};

struct Wheels_m3gq
{
    int main;
    char pad4[0xc];
    int lift;
    int light_on;
    int light_brake;
    int blink_l;
    int blink_r;
    Part_m3gq hub[4];
    char pad64[4];
    Part_m3gq *extras;
};

struct Set_m3gq
{
    Body_m3gq *body;
    Wheels_m3gq *wheels;
};

struct Sets_m3gq
{
    Set_m3gq *set[5];
};

struct Model_m3gq
{
    Sets_m3gq *sets;
};

struct Car_m3gq
{
    int id;
    unsigned int flags;
    char pad8[9];
    char model;
    char colour;
    char pad13[0x1f];
    short spin;
    char pad34[4];
    int braking;
    char pad3c[4];
    short steer;
    char pad42[2];
    short roll;
    char pad46[0xb0 - 0x46];
    char mat_b0[0x40];
    char mat_f0[0x40];
    char pad130[0x2c8 - 0x130];
    float wet;
    char pad2cc[0x2dc - 0x2cc];
    float dry;
    char pad2e0[0x2f0 - 0x2e0];
    unsigned char flags2f0;
    char pad2f1[0x328 - 0x2f1];
    char plate;
    char pad329[0xb50 - 0x329];
    unsigned short tick;
    char padb52[0xc35 - 0xb52];
    unsigned char plate_style;
    char padc36[0xc5c - 0xc36];
    unsigned int lamps;
    char padc60[0xc90 - 0xc60];
    char mat_c90[0x40];
};

extern int g_842038;
extern int g_842040;
extern float g_84203c;
extern int g_683980[];
extern char g_683a30[];
extern int g_5c45f8[];
extern int g_5c460c[];
extern int g_780258;

void FUN_4056d0(int model, float alpha, int pal, int colour);
void FUN_405360(int model, int a, int b, int pal, int colour, int c);
void FUN_4ad410(int model);
void FUN_409ef0();
void FUN_40a010();
void FUN_40a2d0(const Vec3_m3gq *v);
void FUN_40a3e0(float);
void FUN_40a410(float);
float __fastcall FUN_4493a0(int v);
char FUN_4957f0();
char FUN_495b00();
char FUN_4962d0();
int FUN_495860();

void FUN_4ad470(int model, int pal, char colour)
{
    if (g_842038)
    {
        if (g_842040)
            FUN_4056d0(model, g_84203c, pal, colour);
        else
            FUN_405360(model, 1, 0, pal, colour, 0);
    }
    else
        FUN_405360(model, 0, 0, pal, colour, 0);
}

extern const float g_628254;

void FUN_409fd0(void *m);
void FUN_40a220(void *m);
void FUN_40a290(float, float, float);
Model_m3gq *FUN_4866c0(int);

static __forceinline float Ang_m3gq(int a)
{
    return FUN_4493a0(a) * g_628254;
}

void FUN_4ad4d0(Car_m3gq *c, Body_m3gq *b)
{
    if ((c->flags & 0x100) && b->light != -1)
        FUN_4ad470(b->light, g_683980[c->model], c->colour);
    int m;
    if (c->braking > 0)
        m = b->tail_brake;
    else if (!(c->flags & 0x300))
        m = b->tail;
    else
        m = b->tail_on;
    if (m != -1)
        FUN_4ad470(m, g_683980[c->model], c->colour);
}

void FUN_4ad6c0(Car_m3gq *c, Body_m3gq *b)
{
    if (b->blink_l == -1 || b->blink_r == -1)
        return;
    if (!(c->lamps & 0x600))
        return;
    if (c->tick % 30 <= 15)
        return;
    FUN_409ef0();
    if (c->lamps & 0x200)
        FUN_4ad410(b->blink_l);
    if (c->lamps & 0x400)
        FUN_4ad410(b->blink_r);
    FUN_40a010();
}

void FUN_4ad9d0(Car_m3gq *c, Wheels_m3gq *w)
{
    if (w->blink_l == -1 || w->blink_r == -1)
        return;
    if (!(c->lamps & 0x600))
        return;
    if (c->tick % 30 <= 15)
        return;
    FUN_409ef0();
    if (c->lamps & 0x200)
        FUN_4ad410(w->blink_l);
    if (c->lamps & 0x400)
        FUN_4ad410(w->blink_r);
    FUN_40a010();
}

void FUN_4ad880(Car_m3gq *c, Body_m3gq *b)
{
    if (!(c->flags & 0x20))
        return;
    if (!FUN_4957f0() || FUN_495b00() || !FUN_4962d0())
        return;
    char k = c->plate;
    FUN_409ef0();
    FUN_40a2d0(&b->beacon);
    FUN_4ad470(g_5c45f8[FUN_495860() * 5 + k], (int)g_683a30, c->colour);
    FUN_40a010();
}

void FUN_4ad7e0(Car_m3gq *c, Body_m3gq *b)
{
    if (!(c->flags & 0x20))
        return;
    char k = c->plate;
    FUN_409ef0();
    FUN_40a2d0(&b->plate);
    if (g_780258 == 3 || g_780258 == 4)
        FUN_4ad470(g_5c460c[k], (int)g_683a30, 1);
    else if (c->plate_style == 0xff)
        FUN_4ad470(g_5c45f8[k], (int)g_683a30, c->colour);
    else
        FUN_4ad470(g_5c460c[(char)c->plate_style * 5 + k], (int)g_683a30, c->colour);
    FUN_40a010();
}

static __forceinline void Draw_m3gq(int model, int pal, char colour)
{
    if (g_842038)
    {
        if (g_842040)
            FUN_4056d0(model, g_84203c, pal, colour);
        else
            FUN_405360(model, 1, 0, pal, colour, 0);
    }
    else
        FUN_405360(model, 0, 0, pal, colour, 0);
}

static __forceinline void Plain_m3gq(int model)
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

void FUN_4ad720(Body_m3gq *b, Car_m3gq *c)
{
    if (!b->extras || b->extras[0].model == -1)
        return;
    int i = 0;
    do
    {
        FUN_409ef0();
        FUN_40a2d0(&b->extras[i].pos);
        Draw_m3gq(b->extras[i].model, g_683980[c->model], c->colour);
        FUN_40a010();
        i++;
    } while (b->extras[i].model != -1);
}

void FUN_4ada30(Wheels_m3gq *w)
{
    if (!w->extras || w->extras[0].model == -1)
        return;
    int i = 0;
    do
    {
        FUN_409ef0();
        FUN_40a2d0(&w->extras[i].pos);
        Plain_m3gq(w->extras[i].model);
        FUN_40a010();
        i++;
    } while (w->extras[i].model != -1);
}

void FUN_4ad530(Car_m3gq *c, Body_m3gq *b)
{
    float r[3];
    r[0] = Ang_m3gq(c->spin);
    r[1] = -Ang_m3gq(c->steer);
    r[2] = -Ang_m3gq(c->roll);
    FUN_409ef0();
    FUN_40a2d0(&b->wheel[0].pos);
    FUN_40a410(r[0]);
    FUN_40a3e0(r[1]);
    FUN_4ad410(b->wheel[0].model);
    FUN_40a010();
    FUN_409ef0();
    FUN_40a2d0(&b->wheel[1].pos);
    FUN_40a410(r[0] + 3.1415927f);
    FUN_40a3e0(-r[1]);
    FUN_4ad410(b->wheel[1].model);
    FUN_40a010();
    FUN_409ef0();
    FUN_40a2d0(&b->wheel[2].pos);
    FUN_40a3e0(r[2]);
    FUN_4ad410(b->wheel[2].model);
    FUN_40a010();
    if (b->wheel[4].model != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&b->wheel[4].pos);
        FUN_40a3e0(r[2]);
        FUN_4ad410(b->wheel[4].model);
        FUN_40a010();
    }
    FUN_409ef0();
    FUN_40a2d0(&b->wheel[3].pos);
    FUN_40a410(3.1415927f);
    r[2] = -r[2];
    FUN_40a3e0(r[2]);
    FUN_4ad410(b->wheel[3].model);
    FUN_40a010();
    if (b->wheel[5].model != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&b->wheel[5].pos);
        FUN_40a410(3.1415927f);
        FUN_40a3e0(r[2]);
        FUN_4ad410(b->wheel[5].model);
        FUN_40a010();
    }
}

void FUN_4ad8f0(Car_m3gq *c, Wheels_m3gq *w)
{
    float sp = -Ang_m3gq(c->steer);
    FUN_409ef0();
    FUN_40a2d0(&w->hub[0].pos);
    FUN_40a3e0(sp);
    FUN_4ad410(w->hub[0].model);
    FUN_40a010();
    FUN_409ef0();
    FUN_40a2d0(&w->hub[1].pos);
    FUN_40a410(3.1415927f);
    float ns = -sp;
    FUN_40a3e0(ns);
    FUN_4ad410(w->hub[1].model);
    FUN_40a010();
    if (w->hub[2].model != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&w->hub[2].pos);
        FUN_40a3e0(sp);
        FUN_4ad410(w->hub[2].model);
        FUN_40a010();
    }
    if (w->hub[3].model != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&w->hub[3].pos);
        FUN_40a410(3.1415927f);
        FUN_40a3e0(ns);
        FUN_4ad410(w->hub[3].model);
        FUN_40a010();
    }
}

static __forceinline void Shadow_m3gq(Car_m3gq *c, int model)
{
    if (c->wet > 0.0f)
    {
        float a = 1.0f - c->dry;
        if (a <= 1.1920929e-07f)
            a = 1.1920929e-07f;
        FUN_4056d0(model, a, 0, -1);
    }
    else
        FUN_405360(model, 0, 0, 0, -1, 0);
}

static __forceinline void ShadowB_m3gq(Car_m3gq *c, Body_m3gq *b)
{
    if (c->wet > 0.0f)
    {
        float a = 1.0f - c->dry;
        if (a <= 1.1920929e-07f)
            a = 1.1920929e-07f;
        FUN_4056d0(b->shadow, a, 0, -1);
    }
    else
        FUN_405360(b->shadow, 0, 0, 0, -1, 0);
}

static __forceinline void WheelLight_m3gq(Car_m3gq *c, Wheels_m3gq *w)
{
    int m;
    if (c->braking > 0)
        m = w->light_brake;
    else if (c->flags & 0x300)
        m = w->light_on;
    else
        return;
    if (m != -1)
        FUN_4ad410(m);
}

void FUN_4adbc0(Car_m3gq *c)
{
    Body_m3gq *b = FUN_4866c0(c->model)->sets->set[0]->body;
    Wheels_m3gq *w = FUN_4866c0(c->model)->sets->set[0]->wheels;
    FUN_409fd0(c->mat_f0);
    FUN_4ad470(b->main, g_683980[c->model], c->colour);
    FUN_4ad4d0(c, b);
    FUN_4ad6c0(c, b);
    FUN_4ad720(b, c);
    FUN_4ad7e0(c, b);
    FUN_4ad880(c, b);
    FUN_40a010();
    if (b->shadow != -1)
    {
        FUN_409ef0();
        FUN_40a290(0.0f, 0.1f, 0.0f);
        ShadowB_m3gq(c, b);
        FUN_40a010();
    }
    FUN_4ad530(c, b);
    if (!w)
        return;
    FUN_409ef0();
    FUN_40a220(c->mat_c90);
    FUN_4ad470(w->main, g_683980[c->model], c->colour);
    WheelLight_m3gq(c, w);
    FUN_4ad9d0(c, w);
    FUN_4ada30(w);
    if (w->lift != -1)
    {
        FUN_409ef0();
        FUN_40a290(0.0f, 0.1f, 0.0f);
        FUN_4ad410(w->lift);
        FUN_40a010();
    }
    FUN_4ad8f0(c, w);
    FUN_40a010();
}

void FUN_4add80(Car_m3gq *c)
{
    Body_m3gq *b = FUN_4866c0(c->model)->sets->set[1]->body;
    Wheels_m3gq *w = FUN_4866c0(c->model)->sets->set[1]->wheels;
    FUN_409fd0(c->mat_f0);
    FUN_4ad470(b->main, g_683980[c->model], c->colour);
    FUN_4ad4d0(c, b);
    FUN_4ad6c0(c, b);
    FUN_4ad720(b, c);
    FUN_4ad7e0(c, b);
    FUN_4ad880(c, b);
    FUN_40a010();
    if (b->shadow != -1)
        Shadow_m3gq(c, b->shadow);
    FUN_4ad530(c, b);
    if (!w)
        return;
    FUN_409ef0();
    FUN_40a220(c->mat_c90);
    FUN_4ad470(w->main, g_683980[c->model], c->colour);
    WheelLight_m3gq(c, w);
    FUN_4ad9d0(c, w);
    FUN_4ada30(w);
    if (w->lift != -1)
        FUN_4ad410(w->lift);
    FUN_4ad8f0(c, w);
    FUN_40a010();
}

void FUN_4adf00(Car_m3gq *c, Body_m3gq *b, Wheels_m3gq *w)
{
    FUN_409fd0(c->mat_f0);
    FUN_4ad470(b->main, g_683980[c->model], c->colour);
    FUN_4ad4d0(c, b);
    FUN_4ad6c0(c, b);
    FUN_4ad7e0(c, b);
    FUN_4ad880(c, b);
    FUN_40a010();
    if (b->shadow != -1)
        Shadow_m3gq(c, b->shadow);
    if (!w)
        return;
    FUN_409ef0();
    FUN_40a220(c->mat_c90);
    FUN_4ad470(w->main, g_683980[c->model], c->colour);
    WheelLight_m3gq(c, w);
    FUN_4ad9d0(c, w);
    if (w->lift != -1)
        FUN_4ad410(w->lift);
    FUN_40a010();
}

void FUN_4ae030(Car_m3gq *c)
{
    Body_m3gq *b = FUN_4866c0(c->model)->sets->set[2]->body;
    Wheels_m3gq *w = FUN_4866c0(c->model)->sets->set[2]->wheels;
    FUN_4adf00(c, b, w);
}

void FUN_4ae070(Car_m3gq *c)
{
    Body_m3gq *b = FUN_4866c0(c->model)->sets->set[3]->body;
    Wheels_m3gq *w = FUN_4866c0(c->model)->sets->set[3]->wheels;
    FUN_4adf00(c, b, w);
}

void FUN_4ae0b0(Car_m3gq *c)
{
    Body_m3gq *b = FUN_4866c0(c->model)->sets->set[4]->body;
    Wheels_m3gq *w = FUN_4866c0(c->model)->sets->set[4]->wheels;
    FUN_4adf00(c, b, w);
}

struct Racer_m3gq
{
    int id;
    unsigned int flags;
    unsigned char hidden;
    char pad9[8];
    char model;
    char pad12[0x5c - 0x12];
    char track[0xb0 - 0x5c];
    char mat_b0[0x40];
    char padf0[0x260 - 0xf0];
    unsigned short lap;
    char pad262[0x2f0 - 0x262];
    unsigned char flags2f0;
    char pad2f1[3];
    int boost;
    char pad2f8[0x328 - 0x2f8];
    char set;
    char pad329[0xb53 - 0x329];
    unsigned char blink;
    char padb54[0xb62 - 0xb54];
    unsigned short blink_a;
    unsigned short blink_b;
    char padb66[2];
    float fade;
    unsigned char boosting;
    char padb6d[1];
    short spin;
    short bob;
    char padb72[0xc5c - 0xb72];
    unsigned int lamps;
    char padc60[0xd14 - 0xc60];
    int mode;
    int timer;
};

struct Net_7f9460_m3gq
{
    int FUN_55a930();
};

extern Net_7f9460_m3gq g_7f9460;
extern Racer_m3gq *g_799d18;
extern int g_78026c;
extern unsigned char g_7c24c9;
extern char g_57002c[];
extern char g_57002d[];
extern const float g_5a91bc;

void FUN_409f90(void *m);
void FUN_4044a0();
void FUN_4044c0();
void FUN_4044e0(int);
void FUN_4044f0(int, int, int, int, int);
void FUN_404540();
void FUN_405350();
void FUN_4052b0();
void FUN_4052c0();
float FUN_4ad1e0(Racer_m3gq *);
float FUN_449360(float);
void FUN_40a360(float, float, float);
void FUN_40a440(float);
int FUN_44ff10();
int FUN_440a50(int);
int FUN_46f990(void *, void *);
int FUN_49eed0();

void FUN_4052b0_o();
// NONMATCHING: the EXE keeps the constants 2, 1 and 0 in ebx/edi/eax (register constants) and spills the ghost flag; our build uses immediates
void FUN_4ae0f0(Racer_m3gq *c)
{
    if (g_7f9460.FUN_55a930() && (c->mode == 2 || c->mode == 3))
        return;
    if ((g_780258 == 2 && (c->lamps & 0x80000)) || (g_7f9460.FUN_55a930() && (c->mode == 1 || c->mode == 4 || c->mode == 5)))
    {
        FUN_409f90(c->mat_b0);
        if (g_7f9460.FUN_55a930())
        {
            switch (c->mode)
            {
            case 1:
                goto ghost;
            case 4:
            {
                float y = FUN_449360((float)c->timer * g_5c4744 * g_5a29dc) * 0.5f;
                FUN_40a440((float)(cos(c->timer * g_5a91bc * 3.1415927f) * 0.03926991f));
                FUN_40a410((float)c->timer * g_6280e8 * g_5c4738);
                FUN_40a290(0.0f, y + 7.0f, 0.0f);
                FUN_40a360(0.2f, 0.2f, 0.2f);
                FUN_4044a0();
                FUN_4044e0(8);
                FUN_405360(0x1400000, 0, 0, 0, -1, 0);
                FUN_40a360(1.2f, 1.3f, 1.2f);
                FUN_405360(0x1ee0010, 0, 0, 0, -1, 0);
                FUN_40a360(0.8f, 1.0f, 0.8f);
                FUN_405360(0x1ee0010, 0, 0, 0, -1, 0);
                FUN_40a360(1.0f, 1.0f, 1.0f);
                FUN_405360(0x1ee0010, 0, 0, 0, -1, 0);
                break;
            }
            case 5:
            {
                float y = FUN_449360((float)c->timer * g_5c4744 * g_5a29dc) * 0.25f;
                FUN_40a410((float)c->timer * g_6280e8 * g_5c4740);
                FUN_40a290(0.0f, y + 1.0f, 0.0f);
                FUN_40a360(0.075f, 0.075f, 0.075f);
                FUN_4044a0();
                FUN_4044e0(8);
                FUN_405360(0x1400000, 0, 0, 0, -1, 0);
                break;
            }
            }
        }
        else
        {
        ghost:
            float y = FUN_449360((float)(c->bob % 100) * g_6281c0 * g_5a29dc) * 0.5f + 3.0f;
            FUN_40a410(Ang_m3gq(c->spin));
            FUN_40a290(0.0f, y, 0.0f);
            FUN_4044a0();
            FUN_4044e0(8);
            if (c->flags2f0 & 2)
                FUN_405360((int)g_57002d, 0, 0, 0, -1, 0);
            else
                FUN_405360((int)g_57002c, 0, 0, 0, -1, 0);
        }
        FUN_4044c0();
        FUN_40a010();
        return;
    }
    float fade;
    int ghost;
    if (c->flags & 4)
    {
        fade = c->fade;
        ghost = (c->flags >> 6) & 1;
        if (!ghost)
        {
            c->flags |= 0x40;
            c->fade = 0.5f;
        }
    }
    g_842038 = 0;
    g_842040 = 0;
    g_84203c = 1.0f;
    if (c->flags & 0x40)
    {
        g_842038 = 1;
        fade = FUN_4ad1e0(c);
        if (1.0f > fade)
        {
            g_842040 = 1;
            g_84203c = fade;
        }
    }
    Sets_m3gq *sets = FUN_4866c0(c->model)->sets;
    char set = c->set;
    FUN_4052b0_o();
    switch (set)
    {
    case 0:
        if (sets->set[0])
            FUN_4adbc0((Car_m3gq *)c);
        break;
    case 1:
        if (sets->set[1])
            FUN_4add80((Car_m3gq *)c);
        break;
    case 2:
        if (sets->set[2])
            FUN_4ae030((Car_m3gq *)c);
        break;
    case 3:
        if (sets->set[3])
            FUN_4ae070((Car_m3gq *)c);
        break;
    case 4:
        if (sets->set[4])
            FUN_4ae0b0((Car_m3gq *)c);
        break;
    }
    if (g_842040)
    {
        FUN_4044f0(0, 0, 0, 8, 0x10000000);
        FUN_4044f0(1, 0, 0, 8, 0);
        FUN_405350();
        FUN_4044f0(0, 1, 0, 8, 7);
        FUN_4044f0(1, 1, 0, 8, 7);
    }
    FUN_4052c0();
    if (g_842040)
        FUN_404540();
    if (c->flags & 4)
    {
        c->flags = (c->flags & ~0x40) | ((ghost << 6) & 0x40);
        c->fade = fade;
    }
    FUN_404540();
}

void FUN_4ae5f0(Racer_m3gq *c)
{
    if (c->hidden & 1)
        return;
    if (FUN_44ff10())
        return;
    int ghost = (c->flags >> 6) & 1;
    if (ghost && !(c->lamps & 0x2000))
        return;
    if (ghost == 1 && g_7c24c9)
        return;
    char toggle = g_78026c != 0x12;
    if (c->blink_a)
    {
        if (FUN_440a50(c->id))
            c->blink_a--;
        c->blink ^= toggle;
        if (c->blink)
            return;
    }
    else if (c->blink_b)
    {
        if (g_780258 == 3 || g_780258 == 4 || !c->boosting || !(c->flags2f0 & 2) || c->boost >= 30)
        {
            if (FUN_440a50(c->id))
                c->blink_b--;
            c->blink ^= toggle;
            if (c->blink)
                return;
        }
    }
    int d;
    Racer_m3gq *me = g_799d18;
    if (c->flags & 0x40)
        d = c->lap - me->lap;
    else
        d = FUN_46f990(c->track, me->track);
    if ((g_78026c == 3 && FUN_49eed0() == 4) || (c->flags & 0x40) || (d < 60 && d > -3))
    {
        FUN_409f90(c->mat_b0);
        FUN_4044a0();
        FUN_4044e0(9);
        FUN_4ae0f0(c);
        FUN_4044c0();
        FUN_40a010();
    }
}

KEEP_FUNCTION(FUN_4ae5f0)
