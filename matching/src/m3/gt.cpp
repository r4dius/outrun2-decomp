#include "matching.h"

struct Vec3_m3gt
{
    float x;
    float y;
    float z;
};

struct Car_m3gt
{
    char pad0[4];
    unsigned char flags;
    char pad5[0x10 - 0x5];
    unsigned char rank;
    char pad11[0xb0 - 0x11];
    char mat[0x40];
    char padf0[0x25e - 0xf0];
    unsigned short lap;
    unsigned short pos;
};

struct Slot_m3gt
{
    Car_m3gt *car;
    char pad4[0x38];
};

struct Track_m3gt
{
    char pad0[0xb0];
    int width;
    int height;
    char padb8[0x140 - 0xb8];
    char view[0x40];
};

struct Draw_m3gt
{
    char info[0x14];
    float sx;
    float sy;
    float w;
    float h;
    float x;
    float y;
    unsigned int colour;
    char pad30[0x18];
};

struct Blink_m3gt
{
    float phase;
    float rate;
};

extern Track_m3gt *g_79f574;
extern Slot_m3gt g_799d18[];
extern unsigned char g_79fb50[];
extern int g_78026c;
extern int g_780258;
extern int g_842bf4;
extern int g_842bf8;
extern int g_842bfc;
extern int g_842c00;
extern int g_842c04;
extern int g_842c08;
extern Blink_m3gt g_8448b0[];
extern float g_8447e8;
extern float g_8446f0;
extern float g_8446f4;
extern float g_5c6fd0;

void FUN_409f90(void *m);
void FUN_40a7d0(Vec3_m3gt *out, const Vec3_m3gt *v);
void FUN_40a170(void *m);
void FUN_40a010();
float FUN_449940(int w, int h, Vec3_m3gt *out, const Vec3_m3gt *v);
void FUN_42a070(Draw_m3gt *d);
unsigned char FUN_45a2b0(int rank);
int FUN_44fe40();
void FUN_429580(int id, float x, float y, int frame, int flags, float alpha);
int FUN_4ba0e0(Car_m3gt *car);

// NONMATCHING: 3052 will not give FUN_4bbc70 the EXE's edi register parameter (rival) once its body reads both cars late; stack arguments instead
void FUN_4bbc70(Car_m3gt *player, int slot, Car_m3gt *rival)
{
    Vec3_m3gt v;
    float alpha;
    float rate;
    int far_ids[15];
    int near_ids[15];
    Draw_m3gt d;
    unsigned short rpos = rival->pos;
    far_ids[0] = 0x2c00d7;
    far_ids[1] = 0x2c00d9;
    far_ids[2] = 0x2c00db;
    far_ids[3] = 0x2c00dd;
    far_ids[4] = 0x2b0001;
    far_ids[5] = 0x2b0047;
    far_ids[6] = 0x2b0048;
    far_ids[7] = 0x2b0049;
    far_ids[8] = 0x2b0001;
    far_ids[9] = 0x2b0001;
    far_ids[10] = 0x2b0001;
    far_ids[11] = 0x2b0001;
    far_ids[12] = 0x2b0001;
    far_ids[13] = 0x2b0001;
    far_ids[14] = 0x2b0001;
    near_ids[0] = 0x2c00d8;
    near_ids[1] = 0x2c00da;
    near_ids[2] = 0x2c00dc;
    near_ids[3] = 0x2c00de;
    near_ids[4] = 0x2b0001;
    near_ids[5] = 0x2b0047;
    near_ids[6] = 0x2b0048;
    near_ids[7] = 0x2b0049;
    near_ids[8] = 0x2b0001;
    near_ids[9] = 0x2b0001;
    near_ids[10] = 0x2b0001;
    near_ids[11] = 0x2b0001;
    near_ids[12] = 0x2b0001;
    near_ids[13] = 0x2b0001;
    near_ids[14] = 0x2b0001;
    unsigned short ppos = player->pos;
    Track_m3gt *t = g_79f574;
    v.x = 0.0f;
    v.y = 1.0f;
    v.z = 0.0f;
    FUN_409f90(rival->mat);
    FUN_40a7d0(&v, &v);
    FUN_40a170(t->view);
    FUN_449940(t->width, t->height, &v, &v);
    FUN_40a010();
    int show = 1;
    int diff;
    if (!(rival->flags & 0x60))
        diff = player->lap - rival->lap - ppos + rpos;
    else
        diff = rpos - ppos;
    int edge = 0;
    int ahead = 0;
    int vert = 0;
    int behind = 0;
    g_842bf4 = 0;
    g_842bf8 = edge;
    g_842bfc = ahead;
    g_842c00 = 0;
    g_842c04 = vert;
    g_842c08 = behind;
    if (v.z > 100.0f)
    {
        vert = 2;
        g_842c04 = vert;
    }
    else if (v.z > 0.0f)
    {
        vert = 1;
        g_842c04 = vert;
    }
    else if (-500.0f > v.z)
    {
        g_842bf4 = 1;
        g_842c00 = 1;
    }
    if (diff > 1000)
    {
        ahead = 1;
        g_842bfc = ahead;
        g_842c00 = 1;
    }
    else
    {
        if (diff < -30)
            behind = 2;
        else if (diff < 0)
            behind = 1;
        else
            goto clamp;
        g_842c08 = behind;
    }
clamp:
    if ((-2e+02f) > v.y)
    {
        v.y = (-2.4e+02f);
        edge = 1;
        g_842bf8 = edge;
    }
    if ((-2.5e+02f) > v.x)
    {
        v.x = (-2.9e+02f);
        edge = 1;
        g_842bf8 = edge;
    }
    else if (v.x > 250.0f)
    {
        v.x = 290.0f;
        edge = 1;
        g_842bf8 = edge;
    }
    if (behind == 2)
        show = 0;
    rate = 0.0f;
    if (vert)
    {
        alpha = 0.4f;
        v.x = 0.0f - v.x;
        v.y = (-2.4e+02f);
        g_8448b0[slot].phase = rate;
    }
    else if (!ahead)
    {
        if (!edge)
            alpha = 1.0f;
        else
            alpha = 0.4f;
        rate = (1000 - diff) * 0.002f;
    }
    else if (!edge)
    {
        alpha = 0.4f;
        rate = (1000 - diff) * 0.002f;
    }
    else
    {
        alpha = 0.4f;
        g_8448b0[slot].phase = rate;
    }
    g_8448b0[slot].rate = rate;
    g_8447e8 = alpha;
    g_8446f0 = v.x;
    g_8446f4 = v.y;
    if (!show)
        return;
    FUN_42a070(&d);
    int a = (int)(alpha * 255.0f);
    d.x = v.x + 320.0f;
    d.sx = 1.0f;
    d.sy = 1.0f;
    d.w = 32.0f;
    d.h = 32.0f;
    d.y = 240.0f - v.y - 32.0f;
    d.colour = a << 24 | 0xffffff;
    if (FUN_45a2b0(player->rank) > FUN_45a2b0(rival->rank))
    {
        if (g_78026c == 0xd)
            FUN_429580(far_ids[slot], d.x, d.y, 0, 0, alpha);
        else if (rival->rank * 60 / 4 <= FUN_44fe40() % 60 && FUN_44fe40() % 60 < rival->rank * 60 / 4 + 3)
            FUN_429580(far_ids[slot], d.x, d.y, 0, 0, alpha * 0.5f);
        else if (rival->rank * 60 / 4 + 3 <= FUN_44fe40() % 60 && FUN_44fe40() % 60 < (rival->rank + 1) * 60 / 4 - 3)
            ;
        else if ((rival->rank + 1) * 60 / 4 - 3 <= FUN_44fe40() % 60 && FUN_44fe40() % 60 < (rival->rank + 1) * 60 / 4)
            FUN_429580(far_ids[slot], d.x, d.y, 0, 0, alpha * 0.5f);
        else
            FUN_429580(far_ids[slot], d.x, d.y, 0, 0, alpha);
    }
    else if (diff > -32)
    {
        int frames[4];
        float blink;
        int speed;
        frames[0] = 3;
        frames[1] = 2;
        frames[2] = 1;
        frames[3] = 0;
        if (diff > -3)
        {
            alpha = 1.0f;
            blink = alpha;
            speed = 4;
        }
        else if (diff > -6)
        {
            alpha = 0.3f;
            blink = alpha;
            speed = 4;
        }
        else if (diff > -12)
        {
            alpha = 0.3f;
            blink = alpha;
            speed = 1;
        }
        else
        {
            blink = 0.0f;
            speed = 0;
        }
        FUN_429580(near_ids[slot], d.x, d.y, frames[FUN_45a2b0(rival->rank)], 0, alpha);
        if (g_780258 != 9 && g_780258 != 2 && g_5c6fd0 > (float)FUN_44fe40())
            FUN_429580(0x2c00df, d.x, d.y, 3, 29 - FUN_44fe40() * speed % 30, blink);
    }
    g_8448b0[slot].phase += g_8448b0[slot].rate;
    if (g_8448b0[slot].phase >= 30.0f)
        g_8448b0[slot].phase -= 30.0f;
}

void FUN_4bdaa0(Car_m3gt *player, Car_m3gt *rival, int slot)
{
    FUN_4bbc70(player, slot + 5, rival);
}

KEEP_FUNCTION(FUN_4bdaa0)

void FUN_4bea70(Car_m3gt *player)
{
    for (int i = 0; i < 5; i++)
    {
        Car_m3gt *rival = g_799d18[i + 1].car;
        int slot = rival->rank;
        if (slot >= 3)
            slot = 3;
        if ((g_79fb50[i + 1] & 3) == 2 && FUN_4ba0e0(rival))
            FUN_4bbc70(player, slot, rival);
    }
}

KEEP_FUNCTION(FUN_4bea70)
